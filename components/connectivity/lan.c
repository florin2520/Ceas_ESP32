#include "lan.h"
#include "connectivity.h"
#include "status.h"
#include "test_session.h"
#include "ota_session.h"
#include "ota_transfer.h"
#include "time_sync.h"
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "lwip/sockets.h"
#include "mdns.h"
#include "freertos/FreeRTOS.h"

static httpd_handle_t server;
static esp_netif_t *sta;
static network_settings_t current, requested_config;
static atomic_bool pending, accepted;
static bool mdns_running;
static int64_t mdns_retry_us;
static char token[33];
static const char *const TAG = "lan";

// Cererea web este copiată integral și preluată numai de storage_task.
static portMUX_TYPE clock_lock = portMUX_INITIALIZER_UNLOCKED;
static settings_t clock_active, clock_draft;
static bool clock_writable, clock_pending, clock_busy;
static bool clock_reset;
static uint32_t clock_ticket;
static esp_err_t clock_result;

void connectivity_clock_publish(const settings_t *active, bool writable)
{
    portENTER_CRITICAL(&clock_lock);
    clock_active = *active;
    clock_writable = writable;
    portEXIT_CRITICAL(&clock_lock);
}

bool connectivity_clock_take(settings_t *draft, bool *reset)
{
    portENTER_CRITICAL(&clock_lock);
    bool pending = clock_pending;
    if (pending) {
        *draft = clock_draft;
        *reset = clock_reset;
    }
    clock_pending = false;
    portEXIT_CRITICAL(&clock_lock);
    return pending;
}

void connectivity_clock_complete(const settings_t *active, bool writable, esp_err_t error)
{
    portENTER_CRITICAL(&clock_lock);
    clock_active = *active;
    clock_writable = writable;
    clock_result = error;
    clock_busy = false;
    portEXIT_CRITICAL(&clock_lock);
}

static bool ipv4_local(int fd, uint32_t *address)
{
    struct sockaddr_storage storage = {0};
    socklen_t len = sizeof(storage);
    if (getsockname(fd, (struct sockaddr *)&storage, &len) != 0) return false;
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

static bool sta_socket(int fd, esp_netif_ip_info_t *ip)
{
    uint32_t local;
    return esp_netif_get_ip_info(sta, ip) == ESP_OK && ip->ip.addr &&
           ipv4_local(fd, &local) && local == ip->ip.addr;
}

static esp_err_t open_socket(httpd_handle_t hd, int fd)
{
    esp_netif_ip_info_t ip;
    struct ifreq iface = {0};
    if (!sta_socket(fd, &ip) || esp_netif_get_netif_impl_name(sta, iface.ifr_name) != ESP_OK ||
        setsockopt(fd, SOL_SOCKET, SO_BINDTODEVICE, &iface, sizeof(iface)) != 0) return ESP_FAIL;
    return ESP_OK;
}

static bool allowed(httpd_req_t *req, bool post)
{
    esp_netif_ip_info_t ip;
    char host[80], ip_text[16], hostname[72], origin[96], value[96];
    if (!sta_socket(httpd_req_to_sockfd(req), &ip) ||
        httpd_req_get_hdr_value_str(req, "Host", host, sizeof(host)) != ESP_OK)
        return false;
    network_format_ipv4(ntohl(ip.ip.addr), ip_text);
    snprintf(hostname, sizeof(hostname), "%s.local", current.hostname);
    char *port = strchr(host, ':');
    if (port && strcmp(port, ":80")) return false;
    if (port) *port = 0;
    if (strcmp(host, ip_text) && strcasecmp(host, hostname)) return false;
    if (!post) return true;
    if (connectivity_maintenance_blocked()) return false;
    snprintf(origin, sizeof(origin), "http://%s", host);
    if (httpd_req_get_hdr_value_str(req, "Origin", value, sizeof(value)) != ESP_OK ||
        strcmp(value, origin)) return false;
    return httpd_req_get_hdr_value_str(req, "X-Clock-Token", value, sizeof(value)) == ESP_OK &&
        !strcmp(value, token) &&
        httpd_req_get_hdr_value_str(req, "Content-Type", value, sizeof(value)) == ESP_OK &&
        !strcmp(value, "application/octet-stream");
}

static esp_err_t forbidden(httpd_req_t *req)
{
    httpd_resp_set_status(req, "403 Forbidden");
    return httpd_resp_sendstr(req, "Acces indisponibil");
}

static const char page[] =
    "<!doctype html><html lang=ro><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Ceas ESP32 - Retea</title>"
    "<style>body{font:18px system-ui;max-width:34rem;margin:2rem auto;padding:1rem}"
    "input,button,select{box-sizing:border-box;font:inherit;width:100%;padding:.6rem;margin:.5rem 0}"
    "label{display:block;margin-top:.7rem}#actual{background:#eee;padding:1rem}</style>"
    "<h1>Ceas ESP32</h1><p><a href='/clock'>Configurare ceas si alarma</a> | <a href='/status'>System Status</a> | <a href='/tests'>Hardware Test</a> | <a href='/ota'>Actualizare OTA</a></p><p id=actual>Se citesc setarile...</p>"
    "<h2>Configurare retea</h2><form id=f>"
    "<label>Mod IPv4<select id=mode><option value=dhcp>DHCP (automat)</option>"
    "<option value=static>IP static</option></select></label>"
    "<fieldset id=staticFields><legend>IPv4 static</legend>"
    "<label>Adresa IPv4<input id=ip maxlength=15></label>"
    "<label>Masca<input id=mask maxlength=15></label>"
    "<label>Gateway<input id=gw maxlength=15></label>"
    "<label>DNS<input id=dns maxlength=15></label></fieldset>"
    "<label>Nume mDNS (fara .local)<input id=host required maxlength=32></label>"
    "<label>Server NTP<input id=ntp required maxlength=253></label>"
    "<p id=sync></p>"
    "<p id=target></p><button id=save disabled>Aplica si salveaza</button></form><p id=msg role=status></p>"
    "<script>const q=x=>document.getElementById(x),mode=q('mode'),f=q('f'),"
    "a=q('actual'),t=q('target'),b=q('save'),m=q('msg');let rev=0;"
    "function update(){q('staticFields').disabled=mode.value==='dhcp';"
    "t.textContent='Dupa aplicare: http://'+q('host').value+'.local'+"
    "(mode.value==='static'?' sau http://'+q('ip').value:' (IP obtinut prin DHCP)')}"
    "mode.onchange=update;q('host').oninput=update;q('ip').oninput=update;"
    "function validIPv4(v){const octets=v.split('.');return octets.length===4&&"
    "octets.every(x=>/^[0-9]{1,3}$/.test(x)&&Number(x)<=255)}"
    "async function load(){try{const r=await fetch('/network');if(!r.ok)throw 0;"
    "const v=await r.json();rev=v.revision;mode.value=v.mode;"
    "a.textContent='Adresa actuala: '+v.ip+' | Mod: '+v.mode+' | '+v.hostname+'.local';"
    "for(const k of ['ip','mask','gw','dns'])q(k).value=v[k];q('host').value=v.hostname;"
    "q('ntp').value=v.ntp;q('sync').textContent='Ultima sincronizare NTP: '+v.last_sync;"
    "update();b.disabled=false}catch{m.textContent='Citirea setarilor a esuat.'}}load();"
    "f.onsubmit=async ev=>{ev.preventDefault();"
    "if(mode.value==='static'){for(const k of ['ip','mask','gw','dns']){"
    "if(!validIPv4(q(k).value)){m.textContent='Adresa IPv4 sau masca invalida. Setarile se pastreaza.';"
    "q(k).focus();return}}}b.disabled=true;"
    "const data=[rev,mode.value,q('ip').value,q('mask').value,q('gw').value,q('dns').value,"
    "q('host').value.toLowerCase(),q('ntp').value.toLowerCase()].join('\\n');"
    "try{const r=await fetch('/network',{method:'POST',headers:{'Content-Type':'application/octet-stream',"
    "'X-Clock-Token':document.body.dataset.token},body:new TextEncoder().encode(data)});"
    "m.textContent=await r.text();if(!r.ok)b.disabled=false}"
    "catch{m.textContent='Cererea nu a primit raspuns. Reincarca pagina pentru a verifica setarile. "
    "Daca ai trimis o configuratie valida, incearca adresa indicata.'}};</script>";

static esp_err_t home(httpd_req_t *req)
{
    if (!allowed(req, false)) return forbidden(req);
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    char intro[64];
    snprintf(intro, sizeof(intro), "<body data-token='%s'>", token);
    const char *title = strstr(page, "<h1>");
    httpd_resp_send_chunk(req, page, title - page);
    httpd_resp_sendstr_chunk(req, intro);
    httpd_resp_sendstr_chunk(req, title);
    return httpd_resp_sendstr_chunk(req, NULL);
}

static esp_err_t read_network(httpd_req_t *req)
{
    if (!allowed(req, false)) return forbidden(req);
    esp_netif_ip_info_t ip;
    esp_netif_dns_info_t dns = {0};
    if (esp_netif_get_ip_info(sta, &ip) != ESP_OK) return ESP_FAIL;
    esp_netif_get_dns_info(sta, ESP_NETIF_DNS_MAIN, &dns);
    char address[16], mask[16], gateway[16], dns_text[16], json[560];
    char last_sync[32] = "Nesincronizat";
    time_t last;
    struct tm local;
    if (time_sync_last(&last) && localtime_r(&last, &local))
        strftime(last_sync, sizeof(last_sync), "%Y-%m-%d %H:%M:%S", &local);
    network_format_ipv4(ntohl(ip.ip.addr), address);
    network_format_ipv4(ntohl(ip.netmask.addr), mask);
    network_format_ipv4(ntohl(ip.gw.addr), gateway);
    network_format_ipv4(dns.ip.type == ESP_IPADDR_TYPE_V4 ? ntohl(dns.ip.u_addr.ip4.addr) : 0, dns_text);
    snprintf(json, sizeof(json),
             "{\"revision\":%lu,\"mode\":\"%s\",\"ip\":\"%s\",\"mask\":\"%s\","
             "\"gw\":\"%s\",\"dns\":\"%s\",\"hostname\":\"%s\","
             "\"ntp\":\"%s\",\"last_sync\":\"%s\"}",
             (unsigned long)current.revision, current.dhcp ? "dhcp" : "static",
             address, mask, gateway, dns_text, current.hostname, current.ntp_server, last_sync);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, json);
}

static const char clock_page[] =
    "<!doctype html><html lang=ro><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Ceas ESP32 - Configurare</title>"
    "<style>body{font:16px system-ui;max-width:38rem;margin:2rem auto;padding:0 1rem;color:#24313c}"
    "fieldset{border:1px solid #c8d1d9;border-radius:8px;margin:1rem 0;padding:1rem}"
    "legend{font-weight:600}label{display:flex;align-items:center;justify-content:space-between;gap:1rem;margin:.75rem 0}"
    "input,select,button{font:inherit;padding:.45rem;box-sizing:border-box}input[type=number]{width:6.5rem}"
    "select{max-width:60%}button{margin:.5rem .5rem .5rem 0}#note{min-height:1.5rem}</style>"
    "<h1>Configurare ceas</h1><a href='/'>Configurare retea</a> | <a href='/status'>System Status</a><p id=revision></p>"
    "<form id=clockForm><fieldset id=display><legend>Afisare si temperatura</legend></fieldset>"
    "<fieldset id=light><legend>Luminozitate</legend></fieldset>"
    "<fieldset id=general><legend>Sincronizare si confirmari</legend></fieldset>"
    "<fieldset id=alarm><legend>Alarma</legend><div id=alarmValues></div><div id=days></div></fieldset>"
    "<button id=apply disabled>Salveaza setarile</button><button type=button id=reload>Reciteste</button></form>"
    "<button id=reset disabled>P11 – Resetare parțială</button>"
    "<dialog id=confirmReset><p>Ceasul păstrează rețeaua Wi-Fi, parola și firmware-ul. "
    "Restabilește setările implicite, dezactivează alarma și repornește cu DHCP și ceas.local. "
    "Adresa IP se poate schimba.</p><button id=confirm>Confirmă resetarea</button>"
    "<button id=cancelReset>Anulează</button></dialog>"
    "<p id=note role=status></p>"
    "<script>const q=s=>document.getElementById(s),f=q('clockForm'),b=q('apply'),m=q('note');let rev=0;"
    "const defs=[[1,'Durata orei (s)',1,99,'display'],[2,'Durata datei (s)',1,99,'display'],"
    "[3,'Durata temperaturii (s)',1,99,'display'],[4,'Corectie temperatura (°C)',-9.9,9.9,'display'],"
    "[5,'Cifre minim',0,15,'light'],[6,'Cifre maxim',0,15,'light'],"
    "[7,'Separator minim (%)',2,100,'light'],[8,'Separator maxim (%)',2,100,'light'],"
    "[9,'Interval NTP (min)',1,999,'general'],[12,'Ora alarmei',0,23,'alarmValues'],"
    "[13,'Minute',0,59,'alarmValues']];"
    "function field(p,label,group,el){el.id='p'+p;const l=document.createElement('label');"
    "l.textContent='P'+String(p).padStart(2,'0')+' '+label;l.append(el);q(group).append(l)}"
    "for(const [p,label,min,max,group] of defs){const el=document.createElement('input');"
    "el.type='number';el.min=min;el.max=max;el.step=p===4?'0.1':'1';el.required=true;field(p,label,group,el)}"
    "function select(p,label,group,names){const s=document.createElement('select');"
    "names.forEach((v,i)=>s.add(new Option(v,i)));field(p,label,group,s)}"
    "select(10,'Confirmari sonore','general',['OFF','ON']);"
    "select(14,'Mod','alarmValues',['Dezactivata','O singura data','Zilnic','Luni–vineri','Weekend','Zile alese']);"
    "select(22,'Ritm alarmă','alarmValues',['Clasic','Trei bipuri','Răsărit','Marș']);"
    "['Luni','Marti','Miercuri','Joi','Vineri','Sambata','Duminica'].forEach((d,i)=>{"
    "const el=document.createElement('input');el.type='checkbox';field(i+15,d,'days',el)});"
    "const update=()=>q('days').hidden=q('p14').value!=='5';q('p14').onchange=update;"
    "async function read(){const r=await fetch('/settings',{cache:'no-store'});if(!r.ok)throw 0;return r.json()}"
    "function show(v){rev=v.revision;q('revision').textContent='Revizie '+rev;"
    "for(let i=1;i<=22;i++){if(i===11)continue;const el=q('p'+i);"
    "if(i>=15&&i<=21)el.checked=!!v.values[i];else el.value=i===4?v.values[i]/10:v.values[i]}"
    "update();q('reset').disabled=b.disabled=!v.writable||v.busy}"
    "async function load(){b.disabled=true;try{const v=await read();show(v);"
    "m.textContent=v.busy?'Salvare in curs. Reciteste.':v.writable?'':'Stocare indisponibila.'}"
    "catch{m.textContent='Citirea a esuat. Reciteste.'}}q('reload').onclick=load;load();"
    "const dialog=q('confirmReset');q('reset').onclick=()=>dialog.showModal();"
    "q('cancelReset').onclick=()=>dialog.close();"
    "q('confirm').onclick=()=>{dialog.close();save('reset,'+rev,true)};"
    "f.onsubmit=async e=>{e.preventDefault();const values=[rev];"
    "for(let i=1;i<=22;i++)values.push(i===11?0:i>=15&&i<=21?Number(q('p'+i).checked):"
    "i===4?Math.round(Number(q('p4').value)*10):Number(q('p'+i).value));"
    "if(values[5]>values[6]){m.textContent='Cifre: minimul P05 ('+values[5]+') depășește maximul P06 ('+values[6]+').';return}"
    "if(values[7]>values[8]){m.textContent='Separator: minimul P07 ('+values[7]+'%) depășește maximul P08 ('+values[8]+'%).';return}"
    "if(values[14]===5&&!values.slice(15,22).some(Boolean)){m.textContent='Selectează cel puțin o zi pentru alarmă.';return}"
    "await save(values.join(','),false)};"
    "async function save(body,reset){q('reset').disabled=b.disabled=true;q('reload').disabled=true;"
    "try{const r=await fetch('/settings',{method:'POST',headers:{'Content-Type':'application/octet-stream',"
    "'X-Clock-Token':document.body.dataset.token},body:new TextEncoder().encode(body)});"
    "if(!r.ok){m.textContent=await r.text();q('reset').disabled=b.disabled=r.status===409||r.status===503;return}"
    "const id=(await r.json()).ticket;m.textContent='Salvare in curs...';"
    "for(let n=0;n<40;n++){await new Promise(r=>setTimeout(r,500));const v=await read();"
    "if(v.ticket!==id){show(v);m.textContent='Setarile s-au schimbat. Verifica valorile.';return}"
    "if(!v.busy){if(reset&&v.result==='ok'){m.textContent='Resetare confirmată. Deschide ceas.local după repornire.';return}"
    "show(v);m.textContent=v.result==='ok'?'Setari salvate.':"
    "v.result==='conflict'?'Conflict de revizie. Valorile au fost recitite.':'Salvarea a esuat.';return}}"
    "m.textContent='Rezultat in asteptare. Reciteste setarile.'}"
    "catch{m.textContent='Conexiune intrerupta. Reciteste setarile.'}finally{q('reload').disabled=false}}</script>";

static esp_err_t clock_home(httpd_req_t *req)
{
    if (!allowed(req, false)) return forbidden(req);
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    char intro[64];
    snprintf(intro, sizeof(intro), "<body data-token='%s'>", token);
    const char *title = strstr(clock_page, "<h1>");
    esp_err_t err = httpd_resp_send_chunk(req, clock_page, title - clock_page);
    if (err == ESP_OK) err = httpd_resp_sendstr_chunk(req, intro);
    if (err == ESP_OK) err = httpd_resp_sendstr_chunk(req, title);
    return err == ESP_OK ? httpd_resp_sendstr_chunk(req, NULL) : err;
}

static esp_err_t read_clock(httpd_req_t *req)
{
    if (!allowed(req, false)) return forbidden(req);
    portENTER_CRITICAL(&clock_lock);
    settings_t s = clock_active;
    bool writable = clock_writable, busy = clock_busy;
    uint32_t ticket = clock_ticket;
    esp_err_t result = clock_result;
    portEXIT_CRITICAL(&clock_lock);
    char json[384];
    unsigned used = snprintf(json, sizeof(json),
        "{\"revision\":%lu,\"writable\":%s,\"busy\":%s,\"ticket\":%lu,\"result\":\"%s\",\"values\":[0",
        (unsigned long)s.revision, writable ? "true" : "false", busy ? "true" : "false",
        (unsigned long)ticket, result == ESP_OK ? "ok" : result == ESP_ERR_INVALID_STATE ? "conflict" : "error");
    for (unsigned i = 1; i <= 22; ++i)
        used += snprintf(json + used, sizeof(json) - used, ",%d", (int)s.value[i]);
    snprintf(json + used, sizeof(json) - used, "]}");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, json);
}

static esp_err_t change_clock(httpd_req_t *req)
{
    if (!allowed(req, true)) return forbidden(req);
    if (test_session_busy() || ota_session_busy()) {
        httpd_resp_set_status(req, "409 Conflict");
        return httpd_resp_sendstr(req, "O operatie de intretinere este in curs.");
    }
    char body[160] = {0};
    if (!req->content_len || req->content_len >= sizeof(body))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Lungime invalida");
    size_t read = 0;
    while (read < req->content_len) {
        int n = httpd_req_recv(req, body + read, req->content_len - read);
        if (n <= 0) return ESP_FAIL;
        read += n;
    }
    settings_t draft = {0};
    const bool reset = !strncmp(body, "reset,", 6);
    bool valid = !memchr(body, 0, read);
    if (valid && reset) {
        const char *digits = body + 6;
        const size_t count = strspn(digits, "0123456789");
        valid = count && count <= 10 && !digits[count];
        uint64_t revision = 0;
        for (size_t i = 0; valid && i < count; ++i) revision = revision * 10 + digits[i] - '0';
        valid = valid && revision < UINT32_MAX;
        draft.revision = (uint32_t)revision;
    } else if (valid) valid = settings_decode(&draft, body);
    if (!valid)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Parametri invalidi");
    portENTER_CRITICAL(&clock_lock);
    bool writable = clock_writable;
    bool conflict = clock_busy || draft.revision != clock_active.revision || draft.revision == UINT32_MAX ||
                    (reset && atomic_load(&accepted));
    uint32_t ticket = 0;
    if (writable && !conflict) {
        if (++clock_ticket == 0) ++clock_ticket;
        ticket = clock_ticket;
        clock_draft = draft;
        clock_reset = reset;
        clock_busy = clock_pending = true;
    }
    portEXIT_CRITICAL(&clock_lock);
    if (!writable || conflict) {
        httpd_resp_set_status(req, writable ? "409 Conflict" : "503 Service Unavailable");
        return httpd_resp_sendstr(req, writable ? "Setarile s-au schimbat sau salvarea este in curs. Reciteste." : "Stocare indisponibila.");
    }
    char response[40];
    snprintf(response, sizeof(response), "{\"ticket\":%lu}", (unsigned long)ticket);
    httpd_resp_set_status(req, "202 Accepted");
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, response);
}

static const char status_page[] =
    "<!doctype html><html lang=ro><meta charset=utf-8>"
    "<meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Ceas ESP32 - System Status</title>"
    "<style>body{font:16px system-ui;max-width:42rem;margin:2rem auto;padding:0 1rem;color:#24313c}"
    "nav{display:flex;gap:1rem;flex-wrap:wrap}table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}"
    "th,td{text-align:left;padding:.65rem .5rem;border-bottom:1px solid #d5dce2;overflow-wrap:anywhere}"
    "th{font-weight:500;width:54%}td{font-weight:600}tr.group th{background:#edf1f4;font-weight:650}"
    "#notice{padding:.75rem;background:#e6f4eb;border-radius:6px}#notice.stale{background:#fff1d2;color:#854c00}"
    "table.stale td{color:#68757f}td.error{color:#a44028}</style>"
    "<h1>System Status</h1><nav><a href='/'>Configurare retea</a><a href='/clock'>Configurare ceas</a><a href='/tests'>Hardware Test</a></nav>"
    "<p id=notice role=status class=stale>Se citesc datele...</p><table id=values><tbody id=rows></tbody></table>"
    "<script>const q=s=>document.getElementById(s),notice=q('notice'),table=q('values');"
    "const unavailable='Indisponibil',num=new Intl.NumberFormat('ro-RO',{maximumFractionDigits:4});"
    "const format=(v,unit='')=>v===null||v===undefined?unavailable:num.format(v)+unit;"
    "function uptime(s){if(s==null)return unavailable;const d=Math.floor(s/86400);s%=86400;"
    "return d+' z '+Math.floor(s/3600)+' h '+Math.floor(s%3600/60)+' min '+s%60+' s'}"
    "const groups=[['Sistem',[['firmware','Versiune firmware'],['idf','Versiune ESP-IDF'],"
    "['uptime','Timp de functionare',uptime],['heap','Memorie RAM libera',v=>format(v,' B')],['reset','Cauza ultimei resetari']]],"
    "['Retea si timp',[['ip','Adresa IP'],['mac','Adresa MAC'],['rssi','Semnal Wi-Fi (RSSI)',v=>format(v,' dBm')],"
    "['last_sync','Ultima sincronizare NTP']]],"
    "['Senzori si afisaj',[['temperature_raw','Temperatura masurata',v=>format(v,' °C')],"
    "['temperature_corrected','Temperatura corectata',v=>format(v,' °C')],['adc','Fotorezistor ADC',(v,data)=>v==null?data.adc_state:format(v)],"
    "['digits','Luminozitate cifre',v=>format(v,' / 15')],['separator','Luminozitate separator',v=>format(v,' %')],"
    "['ds18b20','Stare DS18B20'],['ht16k33','Stare HT16K33'],['alarm','Alarma']]]];"
    "for(const [group,fields] of groups){const tr=document.createElement('tr');tr.className='group';"
    "const th=document.createElement('th');th.colSpan=2;th.textContent=group;tr.append(th);q('rows').append(tr);"
    "for(const [key,label] of fields){const row=document.createElement('tr'),name=document.createElement('th'),value=document.createElement('td');"
    "name.scope='row';name.textContent=label;value.id=key;value.textContent=unavailable;row.append(name,value);q('rows').append(row)}}"
    "async function poll(){const abort=new AbortController(),timer=setTimeout(()=>abort.abort(),2500);"
    "try{const r=await fetch('/api/status',{cache:'no-store',signal:abort.signal});if(!r.ok)throw 0;const data=await r.json();"
    "for(const [,fields] of groups)for(const [key,,render] of fields){const value=q(key),v=data[key];"
    "value.textContent=render?render(v,data):v??unavailable;"
    "value.className=v==null||((key==='ds18b20'||key==='ht16k33')&&v!=='OK')?'error':''}"
    "table.classList.remove('stale');notice.className='';notice.textContent='Date actualizate la '+new Date().toLocaleTimeString('ro-RO')}"
    "catch{table.classList.add('stale');notice.className='stale';notice.textContent='Comunicatie intrerupta. Valorile afisate sunt neactualizate.'}"
    "finally{clearTimeout(timer);setTimeout(poll,1000)}}poll();</script>";

static esp_err_t status_home(httpd_req_t *req)
{
    if (!allowed(req, false)) return forbidden(req);
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_sendstr(req, status_page);
}

static esp_err_t read_status(httpd_req_t *req)
{
    if (!allowed(req, false)) return forbidden(req);
    return status_send(req, sta);
}

static const char ota_page[] =
    "<!doctype html><html lang=ro><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Ceas ESP32 - OTA</title><style>body{font:16px system-ui;max-width:38rem;margin:2rem auto;padding:0 1rem;color:#24313c}"
    "nav{display:flex;gap:1rem;flex-wrap:wrap}input,button{font:inherit;margin:.7rem 0;padding:.6rem;box-sizing:border-box;max-width:100%}"
    "#result{background:#edf1f4;padding:1rem;border-radius:6px;min-height:3rem}#digest{overflow-wrap:anywhere;font:13px monospace}</style>"
    "<h1>Actualizare OTA</h1><nav><a href='/'>Configurare retea</a><a href='/clock'>Configurare ceas</a><a href='/status'>System Status</a></nav>"
    "<p>Selecteaza aplicatia Ceas_ESP32 semnata (.bin). Cand apare UPd pe ceas, elibereaza butoanele si tine SW1 apasat 3 secunde.</p>"
    "<label>Imagine firmware<input id=file type=file accept='.bin,application/octet-stream'></label><p id=digest></p>"
    "<button id=start disabled>Cere autorizarea</button> <button id=cancel disabled>Anuleaza</button><p id=result role=status> Alege imaginea. </p>"
    "<script>const q=s=>document.getElementById(s),file=q('file'),start=q('start'),cancel=q('cancel'),r=q('result');let ticket='',working=false,selectedFile=null,selectedDigest='',xhr=null,attempted=false;"
    // SHA-256 independent de Web Crypto, deoarece interfața LAN folosește HTTP.
    "function sha256(data){const k=[0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,"
    "0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,"
    "0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,"
    "0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,"
    "0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,"
    "0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,"
    "0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,"
    "0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2];"
    "const h=new Uint32Array([0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19]);"
    "const n=Math.ceil((data.length+9)/64)*64,m=new Uint8Array(n),v=new DataView(m.buffer),w=new Uint32Array(64);"
    "m.set(data);m[data.length]=128;v.setUint32(n-4,data.length*8);const rr=(x,b)=>(x>>>b)|(x<<(32-b));"
    "for(let off=0;off<n;off+=64){for(let j=0;j<16;j++)w[j]=v.getUint32(off+j*4);"
    "for(let j=16;j<64;j++){const x=w[j-15],y=w[j-2];w[j]=(w[j-16]+(rr(x,7)^rr(x,18)^(x>>>3))+w[j-7]+(rr(y,17)^rr(y,19)^(y>>>10)))>>>0}"
    "let [a,b,c,d,e,f,g,z]=h;for(let j=0;j<64;j++){const t1=(z+(rr(e,6)^rr(e,11)^rr(e,25))+((e&f)^(~e&g))+k[j]+w[j])>>>0;"
    "const t2=((rr(a,2)^rr(a,13)^rr(a,22))+((a&b)^(a&c)^(b&c)))>>>0;z=g;g=f;f=e;e=(d+t1)>>>0;d=c;c=b;b=a;a=(t1+t2)>>>0}"
    "[a,b,c,d,e,f,g,z].forEach((x,j)=>h[j]=(h[j]+x)>>>0)}return Array.from(h,x=>x.toString(16).padStart(8,'0')).join('')}"
    "function controls(){file.disabled=working||!!ticket;start.disabled=file.disabled||!file.files.length;cancel.disabled=!ticket}"
    "file.onchange=()=>{q('digest').textContent='';controls()};"
    "async function command(body){const res=await fetch('/api/ota/request',{method:'POST',headers:{'Content-Type':'application/octet-stream',"
    "'X-Clock-Token':document.body.dataset.token},body:new TextEncoder().encode(body),signal:AbortSignal.timeout(3000)});"
    "if(!res.ok)throw Error(await res.text());return res.json()}"
    "start.onclick=async()=>{if(working||ticket)return;working=true;controls();try{const selected=file.files[0];"
    "if(!selected||selected.size<=4096||selected.size>0x1f0000||selected.size%4096)throw Error('Dimensiune de imagine semnata invalida.');"
    "const data=new Uint8Array(await selected.arrayBuffer());const project=new TextDecoder().decode(data.slice(80,112)).split('\\0')[0];"
    "if(data[0]!==0xe9||data[12]!==5||data[13]!==0||project!=='Ceas_ESP32'||data[data.length-4096]!==0xe7)throw Error('Imagine incompatibila sau fara bloc de semnatura.');"
    "const digest=sha256(data);q('digest').textContent='SHA-256 '+digest;const v=await command('request,'+data.length+','+digest);"
    "selectedFile=selected;selectedDigest=digest;attempted=false;ticket=v.ticket;r.textContent='Cerere primita. Asteapta UPd.';poll()}catch(e){r.textContent=e.message}finally{working=false;controls()}};"
    "cancel.onclick=async()=>{if(xhr){xhr.abort();return}if(ticket)try{await command('cancel,'+ticket)}catch(e){r.textContent=e.message}};"
    "function upload(id){attempted=true;xhr=new XMLHttpRequest();xhr.open('POST','/api/ota/upload');xhr.timeout=210000;"
    "xhr.setRequestHeader('Content-Type','application/octet-stream');xhr.setRequestHeader('X-Clock-Token',document.body.dataset.token);"
    "xhr.setRequestHeader('X-OTA-Request',id);xhr.setRequestHeader('X-OTA-Digest',selectedDigest);"
    "xhr.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.floor(100*e.loaded/e.total);r.textContent=p===100?'Fisier transmis. Verificare pe ceas...':'Transfer '+p+'%'}};"
    "function uncertain(){xhr=null;r.textContent='Transfer intrerupt sau raspuns indisponibil. Verifica System Status dupa reconectare.';setTimeout(poll,500)}"
    "xhr.onload=()=>{const status=xhr.status,response=xhr.responseText;xhr=null;if(status===200){r.textContent=installed;ticket='';controls()}"
    "else{r.textContent=response||'Transfer respins.';setTimeout(poll,500)}};xhr.onerror=xhr.ontimeout=xhr.onabort=uncertain;"
    "r.textContent='Transfer 0%';xhr.send(selectedFile)}"
    "const installed='Imagine verificată. Ceasul va reporni automat. Verifică versiunea în System Status după reconectare.';"
    "async function poll(){if(!ticket)return;const id=ticket;try{const v=await command('status,'+id);"
    "if(ticket!==id)return;const remaining=' ('+v.remaining+' s)';"
    "if(v.state==='queued'||v.state==='waiting'){r.textContent=(v.visible?(v.released?'Tine SW1 apasat 3 secunde.':'Elibereaza butoanele.'):'Asteapta afisarea UPd.')+remaining}"
    "else if(v.state==='authorized'){if(!attempted){upload(id);return}r.textContent='Autorizare confirmata.'+remaining}"
    "else if(v.state==='receiving'||v.state==='verifying'){r.textContent=v.state==='verifying'?'Verificare pe ceas...':'Scriere '+v.progress+'%'}"
    "else{r.textContent=({cancelled:'Cerere anulata.',expired:'Cerere expirata.',rejected:'Cerere respinsa.',failed:'Eroare OTA: '+v.error,done:installed,rebooting:'Ceasul reporneste.'})[v.state]||v.state;ticket='';controls();return}}"
    "catch{r.textContent=attempted?'Rezultat indisponibil. Verifica System Status dupa reconectare.':'Comunicatie intrerupta. Cererea expira automat.';"
    "if(attempted){ticket='';controls();return}}if(ticket===id)setTimeout(poll,500)}controls();</script>";

static esp_err_t ota_home(httpd_req_t *req)
{
    if (!allowed(req, false)) return forbidden(req);
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    char intro[64];
    snprintf(intro, sizeof(intro), "<body data-token='%s'>", token);
    const char *title = strstr(ota_page, "<h1>");
    esp_err_t err = httpd_resp_send_chunk(req, ota_page, title - ota_page);
    if (err == ESP_OK) err = httpd_resp_sendstr_chunk(req, intro);
    if (err == ESP_OK) err = httpd_resp_sendstr_chunk(req, title);
    return err == ESP_OK ? httpd_resp_sendstr_chunk(req, NULL) : err;
}

static bool decode_hex(const char *text, uint8_t *bytes, size_t count)
{
    if (strlen(text) != 2 * count) return false;
    const char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < count; ++i) {
        const char *high = strchr(digits, text[2 * i]);
        const char *low = strchr(digits, text[2 * i + 1]);
        if (!high || !low) return false;
        bytes[i] = (high - digits) * 16 + (low - digits);
    }
    return true;
}

static esp_err_t ota_conflict(httpd_req_t *req)
{
    httpd_resp_set_status(req, "409 Conflict");
    return httpd_resp_sendstr(req, "Cererea OTA nu este disponibila.");
}

static esp_err_t change_ota(httpd_req_t *req)
{
    if (!allowed(req, true)) return forbidden(req);
    char body[112] = {0};
    if (!req->content_len || req->content_len >= sizeof(body))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Lungime invalida");
    size_t read = 0;
    while (read < req->content_len) {
        int n = httpd_req_recv(req, body + read, req->content_len - read);
        if (n <= 0) return ESP_FAIL;
        read += n;
    }
    char *value = strchr(body, ',');
    if (memchr(body, 0, read) || !value || !value[1])
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Comanda invalida");
    *value++ = 0;
    uint8_t ticket[OTA_TICKET_BYTES];
    char response[160];
    const int64_t now = esp_timer_get_time();
    if (!strcmp(body, "request")) {
        char *digest_text = strchr(value, ',');
        uint8_t digest[OTA_DIGEST_BYTES];
        if (!digest_text || digest_text == value || !decode_hex(digest_text + 1, digest, sizeof(digest)))
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Digest invalid");
        *digest_text = 0;
        size_t size = 0;
        for (const char *p = value; *p; ++p) {
            if (*p < '0' || *p > '9' || size > (OTA_MAX_IMAGE_BYTES - (*p - '0')) / 10)
                return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Dimensiune invalida");
            size = size * 10 + (*p - '0');
        }
        if (size <= 4096 || size % 4096) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Dimensiune invalida");
        portENTER_CRITICAL(&clock_lock);
        bool saving = clock_busy;
        portEXIT_CRITICAL(&clock_lock);
        esp_fill_random(ticket, sizeof(ticket));
        if (saving || atomic_load(&accepted) || test_session_busy() || !ota_session_request(ticket, size, digest, now))
            return ota_conflict(req);
        char hex[2 * OTA_TICKET_BYTES + 1];
        for (unsigned i = 0; i < sizeof(ticket); ++i) snprintf(hex + 2 * i, 3, "%02x", ticket[i]);
        snprintf(response, sizeof(response), "{\"ticket\":\"%s\"}", hex);
    } else if (!strcmp(body, "status") || !strcmp(body, "cancel")) {
        if (!decode_hex(value, ticket, sizeof(ticket)))
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Identificator invalid");
        if (!strcmp(body, "cancel")) ota_session_cancel(ticket, now);
        ota_status_t status;
        if (!ota_session_status(ticket, now, &status)) return ota_conflict(req);
        static const char *states[] = {"idle", "queued", "waiting", "authorized", "receiving", "cancelled", "expired", "rejected",
                                       "verifying", "done", "failed", "rebooting"};
        long remaining = status.deadline_us > now ? (status.deadline_us - now + 999999) / 1000000 : 0;
        snprintf(response, sizeof(response), "{\"state\":\"%s\",\"remaining\":%ld,\"visible\":%s,\"released\":%s,\"progress\":%u,\"error\":\"%s\"}",
                 states[status.state], remaining, status.displayed ? "true" : "false", status.released ? "true" : "false",
                 status.progress, esp_err_to_name(status.error));
    } else return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Comanda invalida");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, response);
}

static esp_err_t upload_ota(httpd_req_t *req)
{
    if (!allowed(req, true)) return forbidden(req);
    char ticket_text[2 * OTA_TICKET_BYTES + 1], digest_text[2 * OTA_DIGEST_BYTES + 1];
    uint8_t ticket[OTA_TICKET_BYTES], digest[OTA_DIGEST_BYTES];
    if (httpd_req_get_hdr_value_str(req, "X-OTA-Request", ticket_text, sizeof(ticket_text)) != ESP_OK ||
        httpd_req_get_hdr_value_str(req, "X-OTA-Digest", digest_text, sizeof(digest_text)) != ESP_OK ||
        !decode_hex(ticket_text, ticket, sizeof(ticket)) || !decode_hex(digest_text, digest, sizeof(digest)) ||
        req->content_len <= 4096 || req->content_len > OTA_MAX_IMAGE_BYTES || req->content_len % 4096)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Autorizare sau dimensiune invalida");
    esp_err_t err = ota_transfer_begin(ticket, req->content_len, digest);
    if (err == ESP_ERR_INVALID_STATE) return ota_conflict(req);
    uint8_t block[OTA_CHUNK_BYTES];
    size_t read = 0;
    const int64_t deadline = esp_timer_get_time() + 180000000;
    while (err == ESP_OK && read < req->content_len) {
        const size_t remaining = req->content_len - read;
        const size_t want = remaining < sizeof(block) ? remaining : sizeof(block);
        size_t used = 0;
        while (used < want) {
            if (esp_timer_get_time() >= deadline) { err = ESP_ERR_TIMEOUT; break; }
            int n = httpd_req_recv(req, (char *)block + used, want - used);
            if (n <= 0) { err = n == HTTPD_SOCK_ERR_TIMEOUT ? ESP_ERR_TIMEOUT : ESP_FAIL; break; }
            used += n;
            read += n;
        }
        if (err == ESP_OK) err = ota_transfer_write(block, used);
    }
    if (err == ESP_OK) err = ota_transfer_end();
    if (err != ESP_OK) {
        ota_transfer_abort(err);
        char message[96];
        snprintf(message, sizeof(message), "Eroare OTA: %s", esp_err_to_name(err));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_hdr(req, "Connection", "close");
        esp_err_t reply = httpd_resp_sendstr(req, message);
        return read == req->content_len ? reply : ESP_FAIL;
    }
    httpd_resp_set_type(req, "application/json");
    esp_err_t reply = httpd_resp_sendstr(req, "{\"state\":\"done\"}");
    ota_session_reply_sent(esp_timer_get_time());
    return reply;
}

static const char tests_page[] =
    "<!doctype html><html lang=ro><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Ceas ESP32 - Hardware Test</title><style>body{font:16px system-ui;max-width:42rem;margin:2rem auto;padding:0 1rem;color:#24313c}"
    "nav{display:flex;gap:1rem;flex-wrap:wrap}#buttons,#rhythms{display:grid;grid-template-columns:repeat(auto-fit,minmax(14rem,1fr));gap:.6rem}"
    "button{font:inherit;padding:.7rem;text-align:left}#result{padding:1rem;background:#edf1f4;border-radius:6px;min-height:4rem}"
    "#stop{width:100%;margin:1rem 0;border:1px solid #a44028;color:#a44028}#stop:disabled{display:none}</style>"
    "<h1>Hardware Test</h1><nav><a href='/'>Configurare retea</a><a href='/clock'>Configurare ceas</a><a href='/status'>System Status</a></nav>"
    "<p>Porneste o singura proba. Pentru oprire pe ceas, tine SW1 si SW2 apasate 3 secunde.</p>"
    "<div id=buttons></div><h2>Ritmuri de alarmă</h2><div id=rhythms></div>"
    "<button id=stop disabled>Oprește testul</button><div id=result role=status>Se citesc datele...</div>"
    "<script>const q=s=>document.getElementById(s),area=q('buttons'),r=q('result'),stop=q('stop');let owner=0,current=0,starting=false;"
    "const names=['','Afisaj complet','Segmente','Digiti','Cifre','Separator','Luminozitate','Buzzer','Butoane','DS18B20','Fotorezistor','I2C',"
    "'Clasic','Trei bipuri','Răsărit','Marș'];"
    "const hints=['','Verifica 8.8.8.8.','Verifica segmentul aprins pe toate cifrele.','Verifica pozitia aprinsa de la stanga la dreapta.',"
    "'Verifica forma cifrei pe toate pozitiile.','Verifica aprinderea si stingerea D1/D2.','Verifica variatia luminozitatii.',"
    "'Asculta un singur bip de 500 ms.','Apasa si elibereaza fiecare buton.','Asteapta o citire noua.',"
    "'Umbreste si lumineaza R22.','Asteapta scanarea adreselor 0x08–0x77.'];"
    "const buttons=[];for(let i=1;i<names.length;i++){const b=document.createElement('button');b.textContent=names[i];"
    "b.disabled=true;b.onclick=()=>start(i);(i<=11?area:q('rhythms')).append(b);buttons.push(b)}"
    "async function command(action,value){const res=await fetch('/api/tests',{method:'POST',headers:{'Content-Type':'application/octet-stream',"
    "'X-Clock-Token':document.body.dataset.token},body:new TextEncoder().encode(action+','+value),signal:AbortSignal.timeout(2500)});"
    "if(!res.ok)throw Error(await res.text());return res.json()}"
    "async function start(id){starting=true;buttons.forEach(b=>b.disabled=true);try{const v=await command('start',id);owner=v.ticket;current=v.ticket;"
    "stop.disabled=false;r.textContent='Pornire '+names[id]}catch(e){r.textContent=e.message}finally{starting=false}}"
    "stop.onclick=async()=>{if(current)try{await command('stop',current)}catch(e){r.textContent=e.message}};"
    "function show(v){const active=v.state==='queued'||v.state==='running';current=active?v.ticket:0;"
    "buttons.forEach(b=>b.disabled=active);stop.disabled=!active;if(!active)owner=0;"
    "if(!v.id){r.textContent='Alege o proba.';return}const lines=[names[v.id],hints[v.id]||'Un ciclu de probă. P22 rămâne neschimbat.'];"
    "const state={queued:'Pornire',running:'In curs',done:'Secventa incheiata',stopped:'Oprit',failed:'Eroare'};lines.push(state[v.state]||v.state);"
    "if(v.state==='running'){if(v.id===2)lines.push('Segment '+['a','b','c','d','e','f','g','dp'][v.step]);"
    "if(v.id===3)lines.push('U'+(v.step+1));if(v.id===4)lines.push('Cifra '+v.step);if(v.id===6)lines.push('Nivel '+v.step);"
    "if(v.id===5)lines.push(v.step%2?'Stins':'Aprins');if(v.id===8)for(let i=0;i<2;i++){const bit=1<<i;"
    "lines.push('SW'+(i+1)+' '+(v.keys&bit?'apasat':'eliberat')+' (apasare '+(v.pressed&bit?'OK':'—')+', eliberare '+(v.released&bit?'OK':'—')+')')}}"
    "if(v.id===9)lines.push(v.valid?(v.value/16).toFixed(4)+' °C':'Temperatura indisponibila');"
    "if(v.id===10)lines.push(v.valid?'ADC '+v.value:'ADC indisponibil');"
    "if(v.id===11)lines.push('Adrese detectate: '+(v.addresses.length?v.addresses.join(', '):'niciuna'));"
    "if(v.error!=='ESP_OK')lines.push(v.error);if(v.state==='done'&&v.id<=8)lines.push('Confirma rezultatul prin observatie.');"
    "r.textContent=lines.join(' | ')}"
    "async function poll(){try{if(starting)return;const res=await fetch('/api/tests',{cache:'no-store',signal:AbortSignal.timeout(2500)});"
    "if(!res.ok)throw Error();const v=await res.json();if(starting||(owner&&v.ticket<owner))return;show(v);if(owner&&owner===v.ticket)await command('keep',owner)}"
    "catch{if(!starting){r.textContent='Comunicatie intrerupta. Testul se opreste automat.';buttons.forEach(b=>b.disabled=true);stop.disabled=true}}"
    "finally{setTimeout(poll,500)}}poll();</script>";

static esp_err_t tests_home(httpd_req_t *req)
{
    if (!allowed(req, false)) return forbidden(req);
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    char intro[64];
    snprintf(intro, sizeof(intro), "<body data-token='%s'>", token);
    const char *title = strstr(tests_page, "<h1>");
    esp_err_t err = httpd_resp_send_chunk(req, tests_page, title - tests_page);
    if (err == ESP_OK) err = httpd_resp_sendstr_chunk(req, intro);
    if (err == ESP_OK) err = httpd_resp_sendstr_chunk(req, title);
    return err == ESP_OK ? httpd_resp_sendstr_chunk(req, NULL) : err;
}

static esp_err_t read_tests(httpd_req_t *req)
{
    if (!allowed(req, false)) return forbidden(req);
    const test_result_t v = test_session_snapshot();
    static const char *states[] = {"idle", "queued", "running", "done", "stopped", "failed"};
    char json[1200];
    unsigned used = snprintf(json, sizeof(json),
        "{\"ticket\":%lu,\"id\":%u,\"state\":\"%s\",\"step\":%u,\"keys\":%u,\"pressed\":%u,\"released\":%u,\"valid\":%s,\"value\":%d,\"error\":\"%s\",\"addresses\":[",
        (unsigned long)v.ticket, v.id, states[v.state], v.step, v.keys, v.pressed, v.released,
        v.value_valid ? "true" : "false", v.value, esp_err_to_name(v.error));
    bool first = true;
    for (unsigned address = 0x08; address <= 0x77; ++address) {
        if (v.scan.addresses[address / 8] & (1U << (address % 8))) {
            used += snprintf(json + used, sizeof(json) - used, "%s\"0x%02X\"", first ? "" : ",", address);
            first = false;
        }
    }
    snprintf(json + used, sizeof(json) - used, "]}");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, json);
}

static esp_err_t change_tests(httpd_req_t *req)
{
    if (!allowed(req, true)) return forbidden(req);
    char body[24] = {0};
    if (!req->content_len || req->content_len >= sizeof(body))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Lungime invalida");
    size_t read = 0;
    while (read < req->content_len) {
        int n = httpd_req_recv(req, body + read, req->content_len - read);
        if (n <= 0) return ESP_FAIL;
        read += n;
    }
    char *number = strchr(body, ',');
    if (memchr(body, 0, read) || !number || !number[1])
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Comanda invalida");
    *number++ = 0;
    uint32_t value = 0;
    for (const char *p = number; *p; ++p) {
        if (*p < '0' || *p > '9' || value > (UINT32_MAX - (*p - '0')) / 10)
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Parametru invalid");
        value = value * 10 + (*p - '0');
    }
    uint32_t ticket = 0;
    if (!strcmp(body, "start")) {
        if (!hardware_test_duration(value)) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Test invalid");
        portENTER_CRITICAL(&clock_lock);
        bool saving = clock_busy;
        portEXIT_CRITICAL(&clock_lock);
        if (!saving && !atomic_load(&accepted) && !ota_session_busy()) ticket = test_session_request(value, esp_timer_get_time());
    } else if (!strcmp(body, "keep") || !strcmp(body, "stop")) {
        if (test_session_command(value, esp_timer_get_time(), !strcmp(body, "stop"))) ticket = value;
    } else return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Comanda invalida");
    if (!ticket) {
        httpd_resp_set_status(req, "409 Conflict");
        return httpd_resp_sendstr(req, "Testul nu este disponibil sau s-a incheiat.");
    }
    char response[40];
    snprintf(response, sizeof(response), "{\"ticket\":%lu}", (unsigned long)ticket);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, response);
}

static esp_err_t change_network(httpd_req_t *req)
{
    if (!allowed(req, true)) return forbidden(req);
    portENTER_CRITICAL(&clock_lock);
    const bool resetting = clock_busy && clock_reset;
    portEXIT_CRITICAL(&clock_lock);
    if (resetting) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Resetare in curs.");
    if (test_session_busy() || ota_session_busy()) {
        httpd_resp_set_status(req, "409 Conflict");
        return httpd_resp_sendstr(req, "O operatie de intretinere este in curs.");
    }
    if (atomic_load(&accepted)) {
        httpd_resp_set_status(req, "409 Conflict");
        return httpd_resp_sendstr(req, "O modificare este deja in curs.");
    }
    char body[420] = {0};
    if (!req->content_len || req->content_len >= sizeof(body))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Lungime invalida");
    size_t read = 0;
    while (read < req->content_len) {
        int n = httpd_req_recv(req, body + read, req->content_len - read);
        if (n <= 0) return ESP_FAIL;
        read += n;
    }
    network_settings_t draft;
    if (memchr(body, 0, read) || !network_decode(&draft, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "text/plain; charset=utf-8");
        return httpd_resp_sendstr(req, "Parametri IPv4 sau nume invalid. Setarile se pastreaza.");
    }
    if (draft.revision != current.revision || draft.revision == UINT32_MAX) {
        httpd_resp_set_status(req, "409 Conflict");
        return httpd_resp_sendstr(req, "Setarile s-au schimbat. Reincarca pagina.");
    }
    atomic_store(&accepted, true);
    requested_config = draft;
    char response[240], ip[16];
    network_format_ipv4(draft.address, ip);
    snprintf(response, sizeof(response),
             "Se testeaza noua configuratie. Redeschide http://%s.local%s%s dupa reconectare. "
             "La esec se reia configuratia anterioara.",
             draft.hostname, draft.dhcp ? "" : " sau http://", draft.dhcp ? "" : ip);
    httpd_resp_set_status(req, "202 Accepted");
    esp_err_t err = httpd_resp_sendstr(req, response);
    if (err == ESP_OK) atomic_store(&pending, true);
    else atomic_store(&accepted, false);
    return err;
}

bool lan_running(void)
{
    return server != NULL;
}

bool lan_take_request(network_settings_t *settings)
{
    if (!atomic_exchange(&pending, false)) return false;
    *settings = requested_config;
    return true;
}

void lan_stop(void)
{
    if (mdns_running) {
        mdns_free();
        mdns_running = false;
    }
    if (server) {
        httpd_stop(server);
        server = NULL;
    }
    atomic_store(&accepted, false);
    atomic_store(&pending, false);
    mdns_retry_us = 0;
}

void lan_poll_mdns(void)
{
    if (!server || mdns_running || esp_timer_get_time() < mdns_retry_us) return;
    esp_err_t err = mdns_init();
    if (err == ESP_OK) {
        err = mdns_hostname_set(current.hostname);
        if (err == ESP_OK) err = mdns_service_add("Ceas ESP32", "_http", "_tcp", 80, NULL, 0);
        if (err == ESP_OK) mdns_running = true;
        else mdns_free();
    }
    if (err != ESP_OK) {
        mdns_retry_us = esp_timer_get_time() + 10000000;
        ESP_LOGW(TAG, "mDNS (%s), reincercare in 10 s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "mDNS activ (%s.local)", current.hostname);
    }
}

esp_err_t lan_start(esp_netif_t *netif, const network_settings_t *settings)
{
    sta = netif;
    current = *settings;
    uint8_t bytes[16];
    esp_fill_random(bytes, sizeof(bytes));
    for (unsigned i = 0; i < sizeof(bytes); ++i) snprintf(token + i * 2, 3, "%02x", bytes[i]);
    atomic_store(&pending, false);
    atomic_store(&accepted, false);
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 16;
    config.stack_size = 6144;
    config.open_fn = open_socket;
    config.recv_wait_timeout = 2;
    config.send_wait_timeout = 2;
    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK) return err;
    const httpd_uri_t routes[] = {
        {.uri = "/", .method = HTTP_GET, .handler = home},
        {.uri = "/network", .method = HTTP_GET, .handler = read_network},
        {.uri = "/network", .method = HTTP_POST, .handler = change_network},
        {.uri = "/clock", .method = HTTP_GET, .handler = clock_home},
        {.uri = "/settings", .method = HTTP_GET, .handler = read_clock},
        {.uri = "/settings", .method = HTTP_POST, .handler = change_clock},
        {.uri = "/status", .method = HTTP_GET, .handler = status_home},
        {.uri = "/api/status", .method = HTTP_GET, .handler = read_status},
        {.uri = "/tests", .method = HTTP_GET, .handler = tests_home},
        {.uri = "/api/tests", .method = HTTP_GET, .handler = read_tests},
        {.uri = "/api/tests", .method = HTTP_POST, .handler = change_tests},
        {.uri = "/ota", .method = HTTP_GET, .handler = ota_home},
        {.uri = "/api/ota/request", .method = HTTP_POST, .handler = change_ota},
        {.uri = "/api/ota/upload", .method = HTTP_POST, .handler = upload_ota},
    };
    for (unsigned i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        err = httpd_register_uri_handler(server, &routes[i]);
        if (err != ESP_OK) {
            lan_stop();
            return err;
        }
    }
    lan_poll_mdns();
    ESP_LOGI(TAG, "Interfata LAN activa (%s.local)", current.hostname);
    return ESP_OK;
}
