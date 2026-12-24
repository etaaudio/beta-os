/* Memory the starter and the receiver share for an update: the receiver fills in header and system, asks, and reads the state.   SPDX-License-Identifier: MIT */
#ifndef UPDATE_SHARED_H
#define UPDATE_SHARED_H
#include <stdatomic.h>
#include <stdint.h>
enum { UPDATE_FD = 4, UPDATE_HEADER = 256, UPDATE_MOST = 16 << 20 };
enum { UP_NOTHING, UP_WRITE, UP_KEEP };                                              /* ask */
enum { UP_READY = 1, UP_TRIAL, UP_WRITING, UP_WRITTEN, UP_FAILED, UP_KEPT };         /* state */
struct update_shared {
    _Atomic uint32_t ask, state;
    char why[64];
    uint8_t header[UPDATE_HEADER], system[UPDATE_MOST];
};
#endif
