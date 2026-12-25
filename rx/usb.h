/* SPDX-License-Identifier: MIT */
#include "../lyte-os/rx/usb.h"
extern bool usb_emulator;   /* before usb_open: play to QEMU's sound device */
unsigned usb_least(void);    /* after usb_open: the smallest block the DAC can have, us */
void usb_block(unsigned us);  /* how much sound a transfer holds, from the next usb_start on */
extern void (*usb_meanwhile)(void);   /* called every now and then while usb_start waits for the DAC; NULL: nothing */
