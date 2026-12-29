/* Memory the starter and the receiver share for an update: the receiver fills in header and system, asks, and reads the state.   SPDX-License-Identifier: MIT */
#ifndef UPDATE_SHARED_H
#define UPDATE_SHARED_H
#include "eta_update.h"
#include <stdatomic.h>
enum { UPDATE_FD = 4, UPDATE_MOST = 16 << 20, UPDATE_BIG = 200 << 20 };   /* over UPDATE_MOST it brings another system too, and is written while it comes */
enum { UP_NOTHING, UP_WRITE, UP_KEEP, UP_TAKE };                                     /* ask */
enum { UP_READY = 1, UP_TRIAL, UP_WRITING, UP_WRITTEN, UP_FAILED, UP_KEPT, UP_STARTING };   /* state */
struct update_shared {
    _Atomic uint32_t ask, state;
    _Atomic uint32_t taken;  /* a large one: so many of them are used, their places in `system` are free again. The starter's */
    _Atomic uint32_t refused;   /* why it failed, ETA_UPD_E... */
    _Atomic uint32_t got;    /* so many bytes of the system are here, in order; for the receiver after a restart of its own */
    _Atomic uint32_t no_way_back;   /* the other system on this card had its one start and didn't stay: ETA warns before it is installed again. The starter's */
    char why[64];
    uint8_t header[ETA_UPD_HDR], system[UPDATE_MOST];
};
/* Signed by one of our keys, for this system and board, newer than what runs, and small enough: 0, else -ETA_UPD_E... Both sides ask it. */
int update_check(const uint8_t header[ETA_UPD_HDR], eta_update *u);
#endif
