/* Memory the starter and the receiver share for an update: the receiver fills in header and system, asks, and reads the state.   SPDX-License-Identifier: MIT */
#ifndef UPDATE_SHARED_H
#define UPDATE_SHARED_H
#include "eta_update.h"
#include <stdatomic.h>
enum { UPDATE_FD = 4, UPDATE_MOST = 16 << 20, UPDATE_BIG = 200 << 20 };   /* over UPDATE_MOST it brings another system too, and is written while it comes */
enum { UP_NOTHING, UP_WRITE, UP_KEEP, UP_TAKE, UP_SWITCH };                          /* ask */
enum { UP_READY = 1, UP_TRIAL, UP_WRITING, UP_WRITTEN, UP_FAILED, UP_KEPT, UP_STARTING,
       UP_SWITCHING, UP_SWITCHED, UP_NOT_SWITCHED };                                 /* state; the last three: to the other system */
enum { OTHER_NONE, OTHER_READY, OTHER_WAITS };                                       /* other: none that can be started; one that can; one whose first start is still to come */
struct update_shared {
    _Atomic uint32_t ask, state;
    _Atomic uint32_t taken;  /* a large one: so many of them are used, their places in `system` are free again. The starter's */
    _Atomic uint32_t refused;   /* why it failed, ETA_UPD_E... */
    _Atomic uint32_t got;    /* so many bytes of the system are here, in order; for the receiver after a restart of its own */
    _Atomic uint32_t no_way_back;   /* the other system on this card had its one start and didn't stay: ETA warns before it is installed again. The starter's */
    _Atomic uint32_t other;   /* another system on this card, OTHER_... The starter's */
    _Atomic uint32_t round;   /* the receiver's: another one for each update that begins anew, after its header is there. So the starter knows whose end a writer's is */
    char why[64];
    uint8_t header[ETA_UPD_HDR], system[UPDATE_MOST];
};
/* Signed by one of our keys, for this system and board, newer than what runs, and small enough: 0, else -ETA_UPD_E... Both sides ask it. */
int update_check(const uint8_t header[ETA_UPD_HDR], eta_update *u);
#endif
