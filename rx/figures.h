/* The starter's figures, "interrupts/s:7,memory:87.1MB,programs:2,cores:5+1+0+1 <what interrupts>", with the USB cycle added.   SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <string.h>
enum { FIGURES = 64 };   /* what fits in ETA's list of DACs */

static inline void figures(char *to, size_t cap, const char *t, unsigned usb_us)   /* 0: no DAC, nothing added */
{
    size_t all = strcspn(t, " "), start = 0;
    const char *p = strstr(t, ",programs:");
    if (p && p < t + all) start = (size_t)(p - t) + 1 + strcspn(p + 1, ", ");   /* after the programs */
    if (!usb_us || !start) { snprintf(to, cap, "%s", t); return; }
    char usb[24];
    size_t k = (size_t)snprintf(usb, sizeof usb, ",usb:%uus", usb_us), rest = all - start;
    if (all + k > FIGURES) rest = 0;   /* half a count would be a wrong one: leave the cores out, whole */
    snprintf(to, cap, "%.*s%s%.*s%s", (int)start, t, usb, (int)rest, t + start, t + all);
}
