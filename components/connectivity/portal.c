#include "connectivity.h"
#include "credentials.h"
#include "lan.h"
#include "time_sync.h"
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "lwip/sockets.h"

static const char *const TAG = "wifi_setup";
enum { GOT_IP = BIT0, DISCONNECTED = BIT1, SCAN_MAX = 20 };
static const int64_t SESSION_US = 600000000;
static const int64_t CONNECT_US = 30000000;
static EventGroupHandle_t events;
static httpd_handle_t server;
static wifi_profile_t active;
static esp_netif_t *ap_netif;
static esp_netif_t *sta_netif;
static network_settings_t active_network;
static atomic_bool requested, closing, saved_ok, serving, uncertain, dhcp_recovery;
static atomic_bool maintenance_blocked;
static atomic_int driver_result = ESP_ERR_NOT_FINISHED;
static int64_t deadline;
static char token[33];

void connectivity_set_maintenance_blocked(bool blocked)
{
    atomic_store(&maintenance_blocked, blocked);
}

bool connectivity_maintenance_blocked(void)
{
    return atomic_load(&maintenance_blocked);
}

esp_err_t connectivity_driver_status(void)
{
    return atomic_load(&driver_result);
}

static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        time_sync_set_online(false);
        xEventGroupClearBits(events, GOT_IP);
        xEventGroupSetBits(events, DISCONNECTED);
    }
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        time_sync_set_online(true);
        xEventGroupSetBits(events, GOT_IP);
    }
    if (base == IP_EVENT && id == IP_EVENT_STA_LOST_IP) {
        time_sync_set_online(false);
        xEventGroupClearBits(events, GOT_IP);
    }
}

static void disconnect_station(void)
{
    time_sync_set_online(false);
    xEventGroupClearBits(events, DISCONNECTED | GOT_IP);
    if (esp_wifi_disconnect() == ESP_OK)
        xEventGroupWaitBits(events, DISCONNECTED, pdTRUE, pdFALSE, pdMS_TO_TICKS(1000));
    xEventGroupClearBits(events, DISCONNECTED | GOT_IP);
}

static esp_err_t apply_ipv4(const network_settings_t *s)
{
    esp_err_t err = esp_netif_set_hostname(sta_netif, s->hostname);
    if (err != ESP_OK) return err;
    if (s->dhcp) {
        err = esp_netif_dhcpc_start(sta_netif);
        return err == ESP_ERR_ESP_NETIF_DHCP_ALREADY_STARTED ? ESP_OK : err;
    }
    err = esp_netif_dhcpc_stop(sta_netif);
    if (err != ESP_OK && err != ESP_ERR_ESP_NETIF_DHCP_ALREADY_STOPPED) return err;
    esp_netif_ip_info_t ip = {
        .ip.addr = htonl(s->address),
        .netmask.addr = htonl(s->mask),
        .gw.addr = htonl(s->gateway),
    };
    err = esp_netif_set_ip_info(sta_netif, &ip);
    if (err != ESP_OK) return err;
    esp_netif_dns_info_t dns = {.ip.type = ESP_IPADDR_TYPE_V4, .ip.u_addr.ip4.addr = htonl(s->dns)};
    return esp_netif_set_dns_info(sta_netif, ESP_NETIF_DNS_MAIN, &dns);
}

static bool connect_with_network(const wifi_credentials_t *credentials,
                                 const network_settings_t *network, int64_t until)
{
    disconnect_station();
    if (!credentials_valid(credentials) || esp_timer_get_time() >= until) return false;
    if (apply_ipv4(network) != ESP_OK) return false;
    wifi_config_t config = {0};
    memcpy(config.sta.ssid, credentials->ssid, credentials->ssid_len);
    memcpy(config.sta.password, credentials->password, credentials->password_len);
    config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    config.sta.pmf_cfg.capable = true;
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &config);
    credentials_clear(&config, sizeof(config));
    if (err != ESP_OK || esp_wifi_connect() != ESP_OK) return false;
    int64_t remaining = until - esp_timer_get_time();
    if (remaining <= 0) return false;
    EventBits_t bits = xEventGroupWaitBits(events, GOT_IP | DISCONNECTED, pdFALSE,
                                           pdFALSE, pdMS_TO_TICKS((remaining + 999) / 1000));
    return (bits & GOT_IP) && !(bits & DISCONNECTED);
}

static bool connect_station(const wifi_credentials_t *credentials, int64_t until)
{
    return connect_with_network(credentials, &active_network, until);
}

static void restore_station(void)
{
    if (credentials_valid(&active.station)) {
        connect_station(&active.station, esp_timer_get_time() + CONNECT_US);
    } else {
        disconnect_station();
    }
}

static bool header_is(httpd_req_t *req, const char *name, const char *expected)
{
    char value[80];
    return httpd_req_get_hdr_value_str(req, name, value, sizeof(value)) == ESP_OK &&
        strcmp(value, expected) == 0;
}

static bool socket_ipv4(int fd, bool peer, uint32_t *address)
{
    struct sockaddr_storage storage = {0};
    socklen_t len = sizeof(storage);
    int status = peer ? getpeername(fd, (struct sockaddr *)&storage, &len) :
                       getsockname(fd, (struct sockaddr *)&storage, &len);
    if (status != 0) return false;
    if (storage.ss_family == AF_INET) {
        *address = ((struct sockaddr_in *)&storage)->sin_addr.s_addr;
        return true;
    }
#if CONFIG_LWIP_IPV6
    if (storage.ss_family == AF_INET6) {
        const struct sockaddr_in6 *v6 = (const struct sockaddr_in6 *)&storage;
        if (IN6_IS_ADDR_V4MAPPED(&v6->sin6_addr)) {
            memcpy(address, &v6->sin6_addr.s6_addr[12], sizeof(*address));
            return true;
        }
    }
#endif
    return false;
}

static bool ap_socket(int fd)
{
    uint32_t local, peer;
    wifi_sta_list_t stations;
    esp_netif_pair_mac_ip_t lease = {0};
    if (!socket_ipv4(fd, false, &local) || local != inet_addr("192.168.4.1") ||
        !socket_ipv4(fd, true, &peer) ||
        esp_wifi_ap_get_sta_list(&stations) != ESP_OK || stations.num != 1) return false;
    memcpy(lease.mac, stations.sta[0].mac, sizeof(lease.mac));
    return esp_netif_dhcps_get_clients_by_mac(ap_netif, 1, &lease) == ESP_OK &&
        lease.ip.addr == peer && peer != 0;
}

static esp_err_t open_socket(httpd_handle_t hd, int fd)
{
    struct ifreq iface = {0};
    if (!ap_socket(fd) || esp_netif_get_netif_impl_name(ap_netif, iface.ifr_name) != ESP_OK ||
        setsockopt(fd, SOL_SOCKET, SO_BINDTODEVICE, &iface, sizeof(iface)) != 0)
        return ESP_FAIL;
    return ESP_OK;
}

static bool local_request(httpd_req_t *req, bool post)
{
    if (atomic_load(&closing) || esp_timer_get_time() >= deadline ||
        !ap_socket(httpd_req_to_sockfd(req)))
        return false;
    if (!header_is(req, "Host", "192.168.4.1") &&
        !header_is(req, "Host", "192.168.4.1:80")) return false;
    if (post) {
        if (!header_is(req, "Origin", "http://192.168.4.1") &&
            !header_is(req, "Origin", "http://192.168.4.1:80")) return false;
        if (!header_is(req, "X-Clock-Token", token) ||
            !header_is(req, "Content-Type", "application/octet-stream")) return false;
    }
    return true;
}

static esp_err_t deny(httpd_req_t *req)
{
    httpd_resp_set_status(req, "403 Forbidden");
    return httpd_resp_sendstr(req, "Acces indisponibil");
}

// Scriptul trimite un corp binar încadrat. SSID-urile scanate sunt afișate ca text.
static const char page[] =
    "<!doctype html><html lang=ro><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Configurare Ceas ESP32</title>"
    "<style>body{font:18px system-ui;max-width:28rem;margin:3rem auto;padding:1rem}"
    "input,button,select{box-sizing:border-box;font:inherit;width:100%;padding:.7rem;margin:.5rem 0}"
    "label{display:block;margin-top:1rem}</style><h1>Configurare Wi-Fi</h1>"
    "<button id=scan>Scaneaza retelele</button><select id=net aria-label='Retele disponibile'></select>"
    "<form id=f><label>Retea (SSID)<input id=s required maxlength=32 autocomplete=off></label>"
    "<label>Parola Wi-Fi<input id=p type=password required minlength=8 maxlength=63 autocomplete=new-password></label>"
    "<button id=save>Conecteaza si salveaza</button></form><p id=msg role=status></p>"
    "<button id=dhcp>Revino la DHCP (recuperare acces LAN)</button>"
    "<script>const e=new TextEncoder(),d=new TextDecoder(),s=document.getElementById('s'),"
    "p=document.getElementById('p'),n=document.getElementById('net'),m=document.getElementById('msg'),"
    "b=document.getElementById('save'),scan=document.getElementById('scan');"
    "n.onchange=()=>{s.value=n.value};"
    "scan.onclick=async()=>{scan.disabled=true;b.disabled=true;m.textContent='Scanare...';"
    "try{const r=await fetch('/scan');if(!r.ok)throw 0;n.replaceChildren();"
    "for(const h of await r.json()){const v=d.decode(Uint8Array.from(h.match(/../g),x=>parseInt(x,16)));"
    "const o=new Option(v,v);n.add(o)}if(n.options.length)s.value=n.value;m.textContent='Alege reteaua';}"
    "catch{m.textContent='Scanare esuata. Introdu SSID manual.'}finally{scan.disabled=false;b.disabled=false}};"
    "document.getElementById('f').onsubmit=async ev=>{ev.preventDefault();"
    "const a=e.encode(s.value),k=e.encode(p.value);if(!a.length||a.length>32||k.length<8||k.length>63)"
    "{m.textContent='Verifica lungimile';return}const body=new Uint8Array(2+a.length+k.length);"
    "body.set([a.length,k.length]);body.set(a,2);body.set(k,2+a.length);k.fill(0);p.value='';"
    "b.disabled=scan.disabled=true;m.textContent='Se verifica reteaua...';"
    "try{const r=await fetch('/save',{method:'POST',headers:{'Content-Type':'application/octet-stream',"
    "'X-Clock-Token':document.body.dataset.token},body});m.textContent=await r.text();}"
    "catch{m.textContent='Conexiunea cu ceasul s-a intrerupt. Verifica starea.'}"
    "finally{body.fill(0);b.disabled=scan.disabled=false}};"
    "document.getElementById('dhcp').onclick=async()=>{if(!confirm('Revenire la DHCP?'))return;"
    "try{const r=await fetch('/dhcp',{method:'POST',headers:{'Content-Type':'application/octet-stream',"
    "'X-Clock-Token':document.body.dataset.token},body:new Uint8Array(0)});m.textContent=await r.text();}"
    "catch{m.textContent='Conexiune intrerupta. Verifica ceas.local.'}};</script>";

static esp_err_t home(httpd_req_t *req)
{
    if (!local_request(req, false)) return deny(req);
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    // Tokenul este aleatoriu și exclusiv în documentul sesiunii AP.
    char intro[64];
    snprintf(intro, sizeof(intro), "<body data-token='%s'>", token);
    const char *title = strstr(page, "<h1>");
    httpd_resp_send_chunk(req, page, title - page);
    httpd_resp_sendstr_chunk(req, intro);
    httpd_resp_sendstr_chunk(req, title);
    return httpd_resp_sendstr_chunk(req, NULL);
}

static esp_err_t scan_networks(httpd_req_t *req)
{
    if (!local_request(req, false)) return deny(req);
    atomic_store(&serving, true);
    wifi_scan_config_t config = {0};
    config.scan_time.active.max = 120;
    esp_err_t err = esp_wifi_scan_start(&config, true);
    wifi_ap_record_t records[SCAN_MAX];
    uint16_t count = SCAN_MAX;
    if (err == ESP_OK) err = esp_wifi_scan_get_ap_records(&count, records);
    if (err != ESP_OK) {
        esp_wifi_clear_ap_list();
        atomic_store(&serving, false);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Scanare esuata");
    }
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_sendstr_chunk(req, "[");
    bool first = true;
    for (unsigned i = 0; i < count; ++i) {
        size_t size = strnlen((const char *)records[i].ssid, 32);
        if (!size) continue;
        char item[68];
        unsigned offset = 0;
        if (!first) item[offset++] = ',';
        item[offset++] = '"';
        for (unsigned j = 0; j < size; ++j) {
            snprintf(item + offset, 3, "%02x", records[i].ssid[j]);
            offset += 2;
        }
        item[offset++] = '"';
        item[offset] = 0;
        httpd_resp_sendstr_chunk(req, item);
        first = false;
    }
    credentials_clear(records, sizeof(records));
    httpd_resp_sendstr_chunk(req, "]");
    err = httpd_resp_sendstr_chunk(req, NULL);
    atomic_store(&serving, false);
    return err;
}

static esp_err_t save_network(httpd_req_t *req)
{
    if (connectivity_maintenance_blocked()) return deny(req);
    if (!local_request(req, true) || atomic_load(&saved_ok)) return deny(req);
    if (req->content_len < 11 || req->content_len > 97)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Lungime invalida");

    atomic_store(&serving, true);
    uint8_t body[97] = {0};
    size_t read = 0;
    while (read < req->content_len && esp_timer_get_time() < deadline) {
        int n = httpd_req_recv(req, (char *)body + read, req->content_len - read);
        if (n <= 0) break;
        read += n;
    }
    wifi_credentials_t draft = {.revision = active.station.revision};
    bool valid = read == req->content_len && credentials_decode(&draft, body, read);
    credentials_clear(body, sizeof(body));
    esp_err_t err;
    if (!valid) {
        err = httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Date invalide");
    } else {
        int64_t until = esp_timer_get_time() + CONNECT_US;
        if (until > deadline) until = deadline;
        bool connected = connect_station(&draft, until);
        esp_err_t stored = ESP_FAIL;
        if (connected && esp_timer_get_time() < deadline) stored = credentials_save(&draft);
        if (stored == ESP_OK) {
            ++draft.revision;
            active.station = draft;
            httpd_resp_set_hdr(req, "Cache-Control", "no-store");
            err = httpd_resp_sendstr(req, "Retea salvata. Ceasul inchide configurarea.");
            atomic_store(&saved_ok, true);
        } else {
            // La expirarea confirmării NVS, rezultatul devine incert. Oprim sesiunea.
            if (stored == ESP_ERR_TIMEOUT || stored == ESP_ERR_INVALID_RESPONSE) {
                atomic_store(&uncertain, true);
                atomic_store(&closing, true);
                err = httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR,
                                          "Rezultat NVS incert. Reporneste ceasul.");
            } else {
                err = httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR,
                                          "Conexiune sau salvare esuata. Incearca din nou.");
                restore_station();
            }
        }
    }
    credentials_clear(&draft, sizeof(draft));
    atomic_store(&serving, false);
    return err;
}

static esp_err_t recover_dhcp(httpd_req_t *req)
{
    if (connectivity_maintenance_blocked()) return deny(req);
    if (!local_request(req, true) || atomic_load(&saved_ok) || req->content_len)
        return deny(req);
    if (!credentials_valid(&active.station)) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Configureaza mai intai reteaua Wi-Fi.");
    }
    esp_err_t err = httpd_resp_sendstr(req, "Se testeaza DHCP. Configurarea se inchide.");
    if (err == ESP_OK) {
        atomic_store(&dhcp_recovery, true);
        atomic_store(&closing, true);
    }
    return err;
}

static esp_err_t start_ap(void)
{
    uint8_t random[16];
    esp_fill_random(random, sizeof(random));
    for (unsigned i = 0; i < sizeof(random); ++i)
        snprintf(token + i * 2, 3, "%02x", random[i]);
    credentials_clear(random, sizeof(random));
    atomic_store(&closing, false);
    atomic_store(&saved_ok, false);
    deadline = esp_timer_get_time() + SESSION_US;
    esp_err_t err = esp_wifi_set_mode(WIFI_MODE_APSTA);
    if (err != ESP_OK) return err;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;
    config.recv_wait_timeout = 2;
    config.send_wait_timeout = 2;
    config.open_fn = open_socket;
    err = httpd_start(&server, &config);
    if (err != ESP_OK) goto fail;
    const httpd_uri_t routes[] = {
        {.uri = "/", .method = HTTP_GET, .handler = home},
        {.uri = "/scan", .method = HTTP_GET, .handler = scan_networks},
        {.uri = "/save", .method = HTTP_POST, .handler = save_network},
        {.uri = "/dhcp", .method = HTTP_POST, .handler = recover_dhcp},
    };
    for (unsigned i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        err = httpd_register_uri_handler(server, &routes[i]);
        if (err != ESP_OK) goto fail;
    }
    ESP_LOGI(TAG, "Configurare activa 10 min");
    return ESP_OK;
fail:
    if (server) httpd_stop(server);
    server = NULL;
    esp_wifi_set_mode(WIFI_MODE_STA);
    return err;
}

static esp_err_t init_wifi(void)
{
    esp_log_level_set("wifi", ESP_LOG_WARN);
    esp_err_t err = esp_netif_init();
    if (err != ESP_OK) return err;
    err = esp_event_loop_create_default();
    if (err != ESP_OK) return err;
    sta_netif = esp_netif_create_default_wifi_sta();
    if (!sta_netif) return ESP_ERR_NO_MEM;
    ap_netif = esp_netif_create_default_wifi_ap();
    if (!ap_netif) return ESP_ERR_NO_MEM;
    events = xEventGroupCreate();
    if (!events) return ESP_ERR_NO_MEM;
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    init.nvs_enable = 0;
    err = esp_wifi_init(&init);
    if (err != ESP_OK) return err;
    err = esp_wifi_set_storage(WIFI_STORAGE_RAM);
    if (err != ESP_OK) return err;
    err = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, NULL);
    if (err != ESP_OK) return err;
    err = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event, NULL);
    if (err != ESP_OK) return err;
    err = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_LOST_IP, wifi_event, NULL);
    if (err != ESP_OK) return err;
    uint8_t mac[6];
    err = esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
    if (err != ESP_OK) return err;
    wifi_config_t ap = {0};
    ap.ap.ssid_len = snprintf((char *)ap.ap.ssid, sizeof(ap.ap.ssid),
                               "Ceas_ESP32_%02X%02X", mac[4], mac[5]);
    memcpy(ap.ap.password, active.ap_password, strlen(active.ap_password));
    ap.ap.channel = 1;
    ap.ap.authmode = WIFI_AUTH_WPA2_PSK;
    ap.ap.pairwise_cipher = WIFI_CIPHER_TYPE_CCMP;
    ap.ap.max_connection = 1;
    ap.ap.pmf_cfg.capable = true;
    // Configurăm AP înainte de pornire, pentru a evita o rețea neprotejată tranzitorie.
    err = esp_wifi_set_mode(WIFI_MODE_APSTA);
    if (err == ESP_OK) err = esp_wifi_set_config(WIFI_IF_AP, &ap);
    credentials_clear(&ap, sizeof(ap));
    if (err == ESP_OK) err = esp_wifi_set_mode(WIFI_MODE_STA);
    if (err == ESP_OK) err = esp_wifi_start();
    if (err == ESP_OK) {
        // Ceas alimentat continuu: menținem recepția multicast disponibilă.
        const esp_err_t ps_err = esp_wifi_set_ps(WIFI_PS_NONE);
        if (ps_err != ESP_OK) ESP_LOGW(TAG, "Wi-Fi power save (%s)", esp_err_to_name(ps_err));
    }
    return err;
}

static void network_task(void *arg)
{
    esp_err_t err = init_wifi();
    atomic_store(&driver_result, err);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Initializare Wi-Fi (%s)", esp_err_to_name(err));
        vTaskDelete(NULL);
        return;
    }
    if (credentials_valid(&active.station)) restore_station();
    else atomic_store(&requested, true);
    int64_t retry_at = 0;
    int64_t lan_retry = 0;
    for (;;) {
        network_settings_t candidate;
        bool apply = lan_take_request(&candidate);
        if (!server && atomic_exchange(&dhcp_recovery, false)) {
            candidate = active_network;
            candidate.dhcp = 1;
            candidate.address = candidate.mask = candidate.gateway = candidate.dns = 0;
            apply = true;
        }
        if (apply) {
            vTaskDelay(pdMS_TO_TICKS(700));
            lan_stop();
            bool same = candidate.dhcp == active_network.dhcp &&
                        candidate.address == active_network.address &&
                        candidate.mask == active_network.mask &&
                        candidate.gateway == active_network.gateway &&
                        candidate.dns == active_network.dns &&
                        !strcmp(candidate.hostname, active_network.hostname);
            bool connected = same && (xEventGroupGetBits(events) & GOT_IP);
            if (!connected) {
                time_sync_poll(false, active_network.ntp_server);
                connected = connect_with_network(&active.station, &candidate,
                                                 esp_timer_get_time() + CONNECT_US);
            }
            esp_err_t save = connected ? network_store_save(&candidate) : ESP_FAIL;
            if (save == ESP_OK) {
                ++candidate.revision;
                active_network = candidate;
                ESP_LOGI(TAG, "IPv4 revizie %lu", (unsigned long)candidate.revision);
            } else if (save == ESP_ERR_TIMEOUT || save == ESP_ERR_INVALID_RESPONSE) {
                atomic_store(&uncertain, true);
                disconnect_station();
                ESP_LOGW(TAG, "Rezultat NVS IPv4 incert; reporneste");
            } else {
                restore_station();
                ESP_LOGW(TAG, "Configuratia IPv4 anterioara restabilita");
            }
        }
        bool setup = atomic_exchange(&requested, false);
        if (setup && !server && !atomic_load(&uncertain)) {
            lan_stop();
            time_sync_poll(false, active_network.ntp_server);
            err = start_ap();
            if (err != ESP_OK) ESP_LOGW(TAG, "AP (%s)", esp_err_to_name(err));
        }
        if (server && !atomic_load(&serving) &&
            (atomic_load(&saved_ok) || atomic_load(&closing) || esp_timer_get_time() >= deadline)) {
            atomic_store(&closing, true);
            // Lasă răspunsul HTTP să ajungă înainte de oprirea AP.
            vTaskDelay(pdMS_TO_TICKS(1000));
            httpd_stop(server);
            server = NULL;
            credentials_clear(token, sizeof(token));
            esp_wifi_set_mode(WIFI_MODE_STA);
            if (atomic_load(&uncertain)) disconnect_station();
            ESP_LOGI(TAG, "Configurare inchisa");
        }
        if (!server && !atomic_load(&uncertain) && credentials_valid(&active.station) &&
            !(xEventGroupGetBits(events) & GOT_IP) && esp_timer_get_time() >= retry_at) {
            lan_stop();
            time_sync_poll(false, active_network.ntp_server);
            restore_station();
            retry_at = esp_timer_get_time() + 10000000;
        }
        if (!server && !atomic_load(&uncertain) && (xEventGroupGetBits(events) & GOT_IP)) {
            if (!lan_running() && esp_timer_get_time() >= lan_retry) {
                err = lan_start(sta_netif, &active_network);
                if (err != ESP_OK) {
                    ESP_LOGW(TAG, "Interfata LAN (%s)", esp_err_to_name(err));
                    lan_retry = esp_timer_get_time() + 10000000;
                }
            }
        } else if (lan_running()) {
            lan_stop();
        }
        lan_poll_mdns();
        time_sync_poll(!server && !atomic_load(&uncertain), active_network.ntp_server);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

esp_err_t portal_start(const wifi_profile_t *profile, const network_settings_t *network)
{
    active = *profile;
    active_network = *network;
    if (xTaskCreate(network_task, "network_task", 6144, NULL, 5, NULL) != pdPASS) {
        credentials_clear(&active, sizeof(active));
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

void connectivity_request_setup(void)
{
    atomic_store(&requested, true);
}
