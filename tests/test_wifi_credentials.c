#include "../components/connectivity/credentials.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

void check_wifi_credentials(void)
{
    wifi_credentials_t draft = {.revision = 7};
    uint8_t body[97] = {32, 63};
    memset(body + 2, 'S', 32);
    memset(body + 34, 'x', 63);
    assert(credentials_decode(&draft, body, sizeof(body)));
    assert(draft.revision == 7 && draft.ssid_len == 32 && draft.password_len == 63);
    assert(!credentials_decode(&draft, body, sizeof(body) - 1));
    body[0] = 33;
    assert(!credentials_decode(&draft, body, sizeof(body)));
    body[0] = 32;
    body[2] = 0;
    assert(!credentials_decode(&draft, body, sizeof(body)));
    body[2] = 'S';
    body[34] = 0x7f;
    assert(!credentials_decode(&draft, body, sizeof(body)));
    body[0] = 1;
    body[1] = 7;
    memset(body + 2, 'x', 8);
    assert(!credentials_decode(&draft, body, 10));
    credentials_clear(&draft, sizeof(draft));
    assert(!draft.revision && !draft.ssid[0] && !draft.password[0]);
    puts("SIM T4.02 INPUT OK");
}
