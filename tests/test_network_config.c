#include "../components/connectivity/network_config.h"
#include "connectivity.h"
#include "nvs.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void check_reset(void)
{
    const char *name = "test_reset";
    settings_store_t store;
    assert(settings_store_load(&store, name) == ESP_OK);
    settings_t draft = store.active;
    draft.value[2] = 9;
    draft.value[14] = 1;
    assert(settings_store_save(&store, name, &draft) == ESP_OK);
    // Întrerupere între cele două scrieri, cu revizia ceasului deja avansată.
    nvs_handle_t handle;
    assert(nvs_open("clock_network", NVS_READWRITE, &handle) == ESP_OK);
    assert(nvs_set_u64(handle, "reset_pending", (UINT64_C(1) << 32) | 2) == ESP_OK);
    assert(nvs_commit(handle) == ESP_OK);
    nvs_close(handle);
    settings_defaults(&draft);
    draft.revision = 1;
    assert(settings_store_save(&store, name, &draft) == ESP_OK);
    assert(connectivity_reset_resume(&store, name) == ESP_OK);
    assert(store.active.revision == 2 && store.active.value[2] == 5 && !store.active.value[14]);
    assert(connectivity_reset_resume(&store, name) == ESP_OK && store.active.revision == 2);
    assert(nvs_open("clock_network", NVS_READONLY, &handle) == ESP_OK);
    uint64_t marker;
    assert(nvs_get_u64(handle, "reset_pending", &marker) == ESP_ERR_NVS_NOT_FOUND);
    nvs_close(handle);
    puts("SIM P11 OK");
}

void check_network_config(void)
{
    network_settings_t s;
    network_defaults(&s);
    assert(network_valid(&s) && s.dhcp && !strcmp(s.hostname, "ceas") &&
           !strcmp(s.ntp_server, DEFAULT_NTP_SERVER));
    uint32_t value;
    assert(network_parse_ipv4("192.168.0.118", &value) && value == 0xc0a80076);
    assert(!network_parse_ipv4("192.168.0.256", &value));
    assert(!network_parse_ipv4("192.168.0", &value));
    assert(!network_parse_ipv4("192.168.0.1x", &value));
    assert(!network_parse_ipv4("192.168..1", &value));
    assert(!network_parse_ipv4("1.2.3.4.5", &value));
    char request[] = "7\nstatic\n192.168.0.119\n255.255.255.0\n192.168.0.1\n1.1.1.1\nceas-birou\nntp.example.org";
    assert(network_decode(&s, request) && s.revision == 7 && !s.dhcp);
    char out[16];
    network_format_ipv4(s.address, out);
    assert(!strcmp(out, "192.168.0.119"));
    network_settings_t invalid = s;
    invalid.mask = 0xff00ff00U;
    assert(!network_valid(&invalid));
    invalid = s;
    invalid.address = 0xc0a80000U;
    assert(!network_valid(&invalid));
    invalid.address = 0xc0a800ffU;
    assert(!network_valid(&invalid));
    invalid = s;
    invalid.gateway = 0xc0a80101U;
    assert(!network_valid(&invalid));
    invalid = s;
    invalid.dns = 0xe0000001U;
    assert(!network_valid(&invalid));
    invalid = s;
    invalid.address = 0xc0a80402U;
    invalid.gateway = 0xc0a80401U;
    assert(!network_valid(&invalid));
    invalid = s;
    strcpy(invalid.hostname, "-ceas");
    assert(!network_valid(&invalid));
    strcpy(invalid.hostname, "ceas.local");
    assert(!network_valid(&invalid));
    memset(invalid.hostname, 'x', 33);
    invalid.hostname[33] = 0;
    assert(!network_valid(&invalid));
    invalid = s;
    strcpy(invalid.ntp_server, "https://ntp.example.org");
    assert(!network_valid(&invalid));
    strcpy(invalid.ntp_server, "192.168.0.256");
    assert(!network_valid(&invalid));
    strcpy(invalid.ntp_server, "192.168.0.1");
    assert(network_valid(&invalid));
    char bad[] = "8\nstatic\n192.168.0.256\n255.255.255.0\n192.168.0.1\n1.1.1.1\nceas\nntp.example.org";
    assert(!network_decode(&s, bad) && s.address == 0xc0a80077U);
    char overflow[] = "4294967296\ndhcp\n\n\n\n\nceas\nntp.example.org";
    assert(!network_decode(&s, overflow));
    char dhcp[] = "8\ndhcp\n\n\n\n\nceas\nntp.example.org";
    assert(network_decode(&s, dhcp) && s.dhcp && !s.address && s.revision == 8);
    struct {
        uint32_t schema, revision, dhcp, address, mask, gateway, dns;
        char name[64];
    } old = {1, 23, 0, 0xc0a80076U, 0xffffff00U, 0xc0a80001U, 0xc0a80001U, "ceas"};
    assert(network_import_v1(&s, &old, sizeof(old)));
    assert(s.revision == 23 && s.address == 0xc0a80076U && !strcmp(s.ntp_server, DEFAULT_NTP_SERVER));
    old.schema = 9;
    assert(!network_import_v1(&s, &old, sizeof(old)) && s.revision == 23);
    check_reset();
    puts("SIM T4.04 INPUT OK");
}
