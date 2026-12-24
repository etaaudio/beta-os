/* What the first programs, init.c and card.c, share.   SPDX-License-Identifier: MIT */
#include <sys/param.h>
#include <sys/cpuset.h>
#include <sys/reboot.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static long num(const char *name)
{
    union { int i; long l; } v = { .l = 0 };
    size_t n = sizeof v;
    if (sysctlbyname(name, &v, &n, NULL, 0)) return -1;
    return n == sizeof(int) ? v.i : v.l;
}

/* FreeBSD's USB work and every device's interrupt on core 0, so core 0 has nobody to wake elsewhere */
static void usb_on_core_0(void)
{
    cpuset_t s; CPU_ZERO(&s); CPU_SET(0, &s);
    unsigned irqs = 0, threads = 0;
    for (id_t i = 0; i < 256; i++) irqs += !cpuset_setaffinity(CPU_LEVEL_WHICH, CPU_WHICH_IRQ, i, sizeof s, &s);
    int who[] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL };
    size_t n = 0;
    sysctl(who, 3, NULL, &n, NULL, 0);
    struct kinfo_proc *p = malloc(n += 65536);
    if (p && !sysctl(who, 3, p, &n, NULL, 0)) for (size_t i = 0; i < n / sizeof *p; i++)
        if ((p[i].ki_flag & P_KPROC) && (!strcmp(p[i].ki_comm, "usb") || strstr(p[i].ki_tdname, "xhci"))) threads += !cpuset_setaffinity(CPU_LEVEL_WHICH, CPU_WHICH_TID, p[i].ki_tid, sizeof s, &s);
    free(p);
    printf("#### USB on core 0: %u interrupts and %u threads moved\n", irqs, threads);
}

static bool set(const char *name, int v) { return !sysctlbyname(name, NULL, NULL, &v, sizeof v); }

static void on_core(int n)
{
    cpuset_t s; CPU_ZERO(&s); CPU_SET(n, &s);
    if (cpuset_setaffinity(CPU_LEVEL_WHICH, CPU_WHICH_PID, -1, sizeof s, &s)) printf("FAIL not on core %d\n", n);
}
