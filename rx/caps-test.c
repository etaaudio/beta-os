/* What the receiver tells a sender about itself, read as today's senders read it. Run by update-test.sh.   SPDX-License-Identifier: MIT */
#include "eta.h"
#include "eta_update.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t got[ETA_MAX_PACKET];
static size_t len;
void rx_send(const rx_addr *to, const uint8_t *b, size_t n) { (void)to; if (b[3] == ETA_T_CAPS) memcpy(got, b, len = n); }
bool rx_output(eta_format f, uint32_t rate) { (void)f; (void)rate; return true; }
bool rx_update_busy(uint64_t now) { (void)now; return false; }
static const char *other;
const char *rx_other(void) { return other; }
bool rx_update(const uint8_t id[ETA_DEVID_LEN], bool playing, const uint8_t *b, size_t n, uint64_t now, uint8_t is[2], uint32_t *place)
{ (void)id; (void)playing; (void)b; (void)n; (void)now; (void)is; (void)place; return false; }

static eta_tlv_index caps(uint64_t now)
{
    uint8_t b[200], one = ETA_VERSION;
    static const uint8_t me[ETA_DEVID_LEN] = { 7 };
    eta_tlv_index t;
    eta_ctrl_begin(b, sizeof b, ETA_T_HELLO, 1);
    eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_VERSIONS, &one, 1);
    eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_NAME, "test", 4);
    eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_DEVICE_ID, me, sizeof me);
    len = 0;
    rx_packet(b, (size_t)eta_ctrl_finish(b), &(rx_addr){ .ip = { 1 }, .port = 5 }, now);
    assert(len && !eta_tlv_index_build(got, len, &t));
    return t;
}

int main(void)
{
    char system[ETA_UPD_NAME], version[ETA_UPD_VER];
    static const uint8_t id[ETA_DEVID_LEN] = { 9 };
    rx_init("Beta-OS", 20, id, 1, 1500);
    rx_no_way_back(true); other = "ode-os";
    eta_tlv_index t = caps(1000000000);
    assert(!t.v[ETA_TAG_SYSTEM] && !t.v[ETA_TAG_NO_WAY_BACK] && !t.v[ETA_TAG_OTHER_SYSTEM]);   /* a card without updates: no word on it */
    for (int yes = 0; yes < 2; yes++) {
        rx_system("beta-os 2.4.0"); rx_no_way_back(yes); other = yes ? "ode-os" : NULL;
        t = caps((uint64_t)(5 + yes) * 1000000000);
        assert(!eta_system_parse(t.v[ETA_TAG_SYSTEM], t.n[ETA_TAG_SYSTEM], system, version) && !strcmp(system, "beta-os") && !strcmp(version, "2.4.0"));
        if (yes) assert(t.n[ETA_TAG_NO_WAY_BACK] == 1 && *t.v[ETA_TAG_NO_WAY_BACK] == 1); else assert(!t.v[ETA_TAG_NO_WAY_BACK]);
        if (yes) assert(t.n[ETA_TAG_OTHER_SYSTEM] == 6 && !memcmp(t.v[ETA_TAG_OTHER_SYSTEM], "ode-os", 6)); else assert(!t.v[ETA_TAG_OTHER_SYSTEM]);
    }
    puts("ok   no way back, and another system to start: said when it is so, and the system's name reads as before");
}
