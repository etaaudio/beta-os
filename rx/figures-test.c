/* cc -Wall -Wextra -Werror rx/figures-test.c -o /tmp/figures-test && /tmp/figures-test   SPDX-License-Identifier: MIT */
#include "figures.h"
#include <stdlib.h>
static void ck(const char *in, unsigned us, const char *want)
{
    char b[192];
    figures(b, sizeof b, in, us);
    if (strcmp(b, want) || strcspn(b, " ") > FIGURES) { printf("FAIL figures: %s\n  gave %s\n", in, b); exit(1); }
}
int main(void)
{
    ck("interrupts/s:7,memory:87.1MB,programs:2,cores:5+1+0+1 xhci0:4", 125, "interrupts/s:7,memory:87.1MB,programs:2,usb:125us,cores:5+1+0+1 xhci0:4");
    ck("interrupts/s:7,memory:87.1MB,programs:2,started-in:4.7s ", 1000, "interrupts/s:7,memory:87.1MB,programs:2,usb:1000us ");
    ck("interrupts/s:1234,memory:87.1MB,programs:2,cores:1200+21+10+3 xhci0:900", 125, "interrupts/s:1234,memory:87.1MB,programs:2,usb:125us xhci0:900");
    ck("interrupts/s:7,memory:87.1MB,programs:2", 2000, "interrupts/s:7,memory:87.1MB,programs:2,usb:2000us");
    ck("interrupts/s:7,memory:87.1MB,programs:2 x", 0, "interrupts/s:7,memory:87.1MB,programs:2 x");
    ck("something else", 125, "something else");
    puts("ok   the figures: the USB cycle fits in, the cores never cut in half");
    return 0;
}
