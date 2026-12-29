/* An update over the network: the receiver's rules. eta-protocol's docs/update.md says which.   SPDX-License-Identifier: MIT */
#ifndef UPDATE_RULES_H
#define UPDATE_RULES_H
#include "update_shared.h"
#include <stdbool.h>
#include <stddef.h>
typedef struct { uint8_t state, why; uint32_t place; } update_answer;
void update_init(struct update_shared *m);   /* NULL: this card can't be updated */
bool update_busy(uint64_t now);              /* no music now */
bool update_no_way_back(void);               /* CAPS says so */
const char *update_other(void);              /* the other system on this card, if it can be started: CAPS names it. Else NULL */
/* One UPDATE from the paired sender `who`. False: it can't be read, or no updates here: no answer. */
bool update_message(const uint8_t who[16], bool playing, const uint8_t *b, size_t n, uint64_t now, update_answer *a);
#endif
