/* Run by update-test.sh.   SPDX-License-Identifier: MIT */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "usb_error.h"

int main(void)
{
    char e[8];
    usb_error("ugen0.1: <Broadcom> at usbus0\n", e, sizeof e); assert(!*e);
    usb_error("", e, sizeof e); assert(!*e);
    usb_error("x: set address failed (USB_ERR_IOERROR, ignored)\nx: at addr 2 failed, USB_ERR_STALLED\nuhub0: 4 ports\n", e, sizeof e);
    assert(!strcmp(e, "STALLED"));
    usb_error("USB_ERR_SHORT_XFER", e, sizeof e); assert(!strcmp(e, "SHORT_X"));   /* cut, not over the end */
    usb_error("cut off: USB_ERR_", e, sizeof e); assert(!*e);
    puts("usb error: ok");
}
