/* Where does the memory go when the DAC starts over? restart <times> [emulator]: starts it that often with silence, tells what is in use.   SPDX-License-Identifier: MIT */
#include "../rx/usb.h"
#include <sys/types.h>
#include <sys/sysctl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
static double mb(const char *n) { u_int v = 0; size_t l = sizeof v; return sysctlbyname(n, &v, &l, NULL, 0) ? -1 : v * (getpagesize() / 1048576.); }
int main(int c, char **v)
{
    int times = c > 1 ? atoi(v[1]) : 10;
    usb_emulator = c > 2;
    if (!usb_open()) { printf("%s\n", usb_why()); return 1; }
    usb_format f[16];
    if (!usb_formats(f, 16)) return 1;
    for (int i = 0; i <= times; i++) {
        usb_block(i % 2 ? 1000 : 2000);
        if (!usb_start(f[0].bytes, f[0].rate)) { printf("%d: %s\n", i, usb_why()); return 1; }
        for (uint64_t t = now_ns() + 200000000; now_ns() < t; usleep(500)) {
            uint32_t k;
            if (!usb_collect()) { printf("%d: %s\n", i, usb_why()); return 1; }
            while (usb_piece(&k) && usb_send()) {}
        }
        if (i % 10 == 0) printf("%3d starts: free %.2f inactive %.2f active %.2f wired %.2f MB\n", i, mb("vm.stats.vm.v_free_count"), mb("vm.stats.vm.v_inactive_count"),
                                mb("vm.stats.vm.v_active_count"), mb("vm.stats.vm.v_wire_count"));
    }
}
