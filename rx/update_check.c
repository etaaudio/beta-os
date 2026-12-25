/* Which updates this system takes.   SPDX-License-Identifier: MIT */
#include "update_shared.h"

#ifndef UPDATE_KEYS
#define UPDATE_KEYS { 0 }   /* no key: no update is taken */
#endif
static const uint8_t keys[][ETA_UPD_KEY] = { UPDATE_KEYS };

int update_check(const uint8_t header[ETA_UPD_HDR], eta_update *u)
{
    int bad = eta_update_verify(header, ETA_UPD_HDR, keys, sizeof keys / sizeof *keys, u);
    return bad ? bad : eta_update_allowed(u, "beta-os", "pi4", VERSION, UPDATE_MOST);
}
