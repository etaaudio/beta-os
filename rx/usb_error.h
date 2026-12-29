/* The last USB error in the system's messages, without its "USB_ERR_"; empty if there is none.   SPDX-License-Identifier: MIT */
#include <string.h>

static void usb_error(const char *log, char *to, size_t cap)
{
    const char *last = NULL;
    for (const char *p = log; (p = strstr(p, "USB_ERR_")); last = p) p += 8;
    size_t n = last ? strspn(last, "ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789") : 0;
    if (n >= cap) n = cap - 1;
    if (n) memcpy(to, last, n);
    to[n] = 0;
}
