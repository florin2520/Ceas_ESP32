#include "network_config.h"
#include <stdio.h>
#include <string.h>

void network_defaults(network_settings_t *s)
{
    *s = (network_settings_t){.dhcp = 1, .hostname = "ceas", .ntp_server = DEFAULT_NTP_SERVER};
}

typedef struct {
    uint32_t schema;
    uint32_t revision, dhcp, address, mask, gateway, dns;
    char hostname[64];
} legacy_network_record_t;
_Static_assert(sizeof(legacy_network_record_t) == 92, "Format NVS v1");

bool network_import_v1(network_settings_t *s, const void *record, size_t size)
{
    if (size != sizeof(legacy_network_record_t)) return false;
    legacy_network_record_t old;
    memcpy(&old, record, size);
    if (old.schema != 1) return false;
    network_settings_t draft;
    network_defaults(&draft);
    draft.revision = old.revision;
    draft.dhcp = old.dhcp;
    draft.address = old.address;
    draft.mask = old.mask;
    draft.gateway = old.gateway;
    draft.dns = old.dns;
    memcpy(draft.hostname, old.hostname, sizeof(draft.hostname));
    if (!network_valid(&draft)) return false;
    *s = draft;
    return true;
}

static bool unicast(uint32_t a)
{
    unsigned first = a >> 24;
    return first > 0 && first != 127 && first < 224;
}

static bool hostname_valid(const char *name)
{
    size_t n = strnlen(name, 64);
    if (!n || n > 32 || name[0] == '-' || name[n-1] == '-') return false;
    for (size_t i = 0; i < n; ++i) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
    }
    return true;
}

static bool server_valid(const char *name)
{
    size_t n = strnlen(name, 254);
    if (!n || n >= 254) return false;
    bool numeric = true;
    unsigned label = 0;
    for (size_t i = 0; i < n; ++i) {
        char c = name[i];
        if (c == '.') {
            if (!label || name[i-1] == '-') return false;
            label = 0;
            continue;
        }
        bool digit = c >= '0' && c <= '9';
        if (!digit && !(c >= 'a' && c <= 'z') && c != '-') return false;
        if (!digit) numeric = false;
        if ((!label && c == '-') || ++label > 63) return false;
    }
    if (!label || name[n-1] == '-') return false;
    if (numeric) {
        uint32_t ip;
        return network_parse_ipv4(name, &ip) && unicast(ip);
    }
    return true;
}

bool network_valid(const network_settings_t *s)
{
    if (s->dhcp > 1 || !hostname_valid(s->hostname) || !server_valid(s->ntp_server)) return false;
    if (s->dhcp) return !s->address && !s->mask && !s->gateway && !s->dns;
    uint32_t host = ~s->mask;
    // Mască contiguă și cel puțin două adrese utilizabile.
    if (!s->mask || host < 3 || (host & (host + 1))) return false;
    if (!unicast(s->address) || !unicast(s->gateway) || !unicast(s->dns)) return false;
    if ((s->address & s->mask) != (s->gateway & s->mask) || s->address == s->gateway)
        return false;
    uint32_t a = s->address & host, g = s->gateway & host;
    if (!a || a == host || !g || g == host) return false;
    if ((s->dns & s->mask) == (s->address & s->mask)) {
        uint32_t d = s->dns & host;
        if (!d || d == host) return false;
    }
    // Rezervă subrețeaua punctului de acces pentru configurare și recuperare.
    const uint32_t ap = 0xc0a80400;
    uint32_t common_mask = s->mask & 0xffffff00U;
    return (s->address & common_mask) != (ap & common_mask);
}

bool network_parse_ipv4(const char *text, uint32_t *address)
{
    uint32_t value = 0;
    for (unsigned i = 0; i < 4; ++i) {
        unsigned part = 0, digits = 0;
        while (*text >= '0' && *text <= '9') {
            part = part * 10 + (*text++ - '0');
            if (++digits > 3 || part > 255) return false;
        }
        if (!digits || (i < 3 ? *text != '.' : *text != 0)) return false;
        if (i < 3) ++text;
        value = (value << 8) | part;
    }
    *address = value;
    return true;
}

void network_format_ipv4(uint32_t a, char text[16])
{
    snprintf(text, 16, "%u.%u.%u.%u", (unsigned)(a >> 24),
             (unsigned)(a >> 16 & 255), (unsigned)(a >> 8 & 255), (unsigned)(a & 255));
}

bool network_decode(network_settings_t *s, char *body)
{
    // Revizie, mod, adresă, mască, gateway, DNS, nume și server NTP.
    char *fields[8] = {body};
    for (unsigned i = 1; i < 8; ++i) {
        char *end = strchr(fields[i-1], '\n');
        if (!end) return false;
        *end = 0;
        fields[i] = end + 1;
    }
    if (strchr(fields[7], '\n') || !fields[0][0]) return false;
    network_settings_t draft = {0};
    for (const char *p = fields[0]; *p; ++p) {
        if (*p < '0' || *p > '9' || draft.revision > (UINT32_MAX - (*p - '0')) / 10)
            return false;
        draft.revision = draft.revision * 10 + (*p - '0');
    }
    if (!strcmp(fields[1], "dhcp")) draft.dhcp = 1;
    else if (strcmp(fields[1], "static")) return false;
    if (!draft.dhcp && (!network_parse_ipv4(fields[2], &draft.address) ||
        !network_parse_ipv4(fields[3], &draft.mask) ||
        !network_parse_ipv4(fields[4], &draft.gateway) ||
        !network_parse_ipv4(fields[5], &draft.dns))) return false;
    if (strlen(fields[6]) >= sizeof(draft.hostname)) return false;
    strcpy(draft.hostname, fields[6]);
    if (strlen(fields[7]) >= sizeof(draft.ntp_server)) return false;
    strcpy(draft.ntp_server, fields[7]);
    if (!network_valid(&draft)) return false;
    *s = draft;
    return true;
}
