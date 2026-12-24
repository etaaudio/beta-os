/* First program for trying a kernel: says what it uses and plays silence to the emulator's DAC.   SPDX-License-Identifier: MIT */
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

/* The processor's own counter, which no kernel winds */
static double raw(void)
{
    unsigned long n, hz;
    __asm__ volatile("isb; mrs %0, cntvct_el0; mrs %1, cntfrq_el0" : "=r"(n), "=r"(hz));
    return (double)n / (double)hz;
}

static double told(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }

/* On the core without a clock: does time still run right, and does a nap last as long as asked? */
static void check_clock(void)
{
    set("kern.timecounter.lazy", 1);   /* only in the kernel with the clock broken on purpose */
    double r = raw(), t = told(), worst = 0;
    while (raw() - r < 60) { double off = (told() - t) - (raw() - r); if (off < 0) off = -off; if (off > worst) worst = off; }
    printf("clock against the processor's counter, 60 s busy: at most %.3f ms apart\n", worst * 1e3);
    bool bad = worst > .02;   /* the emulator may pause between the two readings */
    if (bad) { printf("CLOCK WRONG\n"); return; }   /* a nap might never end */
    static const double naps[] = { .02, .2, .5, 2 };
    for (int k = 0; k < 12; k++) {
        double nap = naps[k % 4], busy = raw();
        while (raw() - busy < .37) ;   /* so the last tick is long ago */
        double a = raw(); usleep((useconds_t)(nap * 1e6)); double got = raw() - a;
        printf("nap of %.0f ms took %.1f ms\n", nap * 1e3, got * 1e3);
        bad |= got < nap || got > nap + .2;
    }
    printf("%s\n", bad ? "CLOCK WRONG" : "CLOCK RIGHT");
}

int main(void)
{
    int fd = open("/dev/console", O_RDWR);
    for (int i = 0; i < 3; i++) dup2(fd, i);
    setvbuf(stdout, NULL, _IOLBF, 0);
    sleep(8);   /* the USB device shows up */
    char v[256] = ""; size_t n = sizeof v - 1;
    sysctlbyname("kern.ident", v, &n, NULL, 0);
    long page = getpagesize(), all = num("vm.stats.vm.v_page_count");
    printf("\n#### kernel %s, clock %ld, cores %ld\n", v, num("kern.hz"), num("hw.ncpu"));
    printf("memory: machine %ld KB, for programs %ld KB, free %ld KB, held by the kernel %ld KB\n", num("hw.realmem") / 1024, all * page / 1024,
        num("vm.stats.vm.v_free_count") * page / 1024, num("vm.stats.vm.v_wire_count") * page / 1024);
    int who[] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC }; n = 0;
    sysctl(who, 3, NULL, &n, NULL, 0);
    struct kinfo_proc *p = malloc(n + 65536); n += 65536;
    unsigned kernel = 0, threads = 0, programs = 0;
    if (p && !sysctl(who, 3, p, &n, NULL, 0)) for (size_t i = 0; i < n / sizeof *p; i++) {
        if (p[i].ki_flag & P_KPROC) { kernel++; threads += (unsigned)p[i].ki_numthreads; } else programs++;
    }
    printf("programs %u, of the kernel's own %u with %u threads\n", programs, kernel, threads);
    /* the same busy player each time; only the two switches change */
    static const struct { const char *name; int collect, quiet; const char *away; } ways[] = {
        { "as it was", 0, -1, "0" }, { "collects its USB", 1, -1, "0" }, { "no clock on its core", 0, 1, "0" }, { "both", 1, 1, "0" },
        { "both, and away for 12 ms every second", 1, 1, "12" },
    };
    usb_on_core_0();
    for (int r = 0; r < 20; r++) {
        int w = r % 5, st;
        if (!set("hw.usb.owner_collects", ways[w].collect) || !set("kern.eventtimer.quietcpu", ways[w].quiet)
            || !set("kern.timecounter.alloweddeviation", ways[w].quiet < 0 ? 5 : 0)) printf("FAIL no such switch\n");
        pid_t c = fork();
        if (!c) {
            on_core(1);
            printf("== %s\n", ways[w].name);
            execv("/play", (char *[]){ "play", "-e", "-s", "10", "-n5", "-w", "-p", (char *)ways[w].away, NULL });
            _exit(127);
        }
        waitpid(c, &st, 0);
    }
    set("kern.eventtimer.quietcpu", 1);
    set("kern.timecounter.alloweddeviation", 0);   /* naps go by the exact time, not by that of the last tick */
    on_core(1);
    check_clock();
    printf("THE END\n");
    sleep(1);
    reboot(RB_POWEROFF);
    for (;;) pause();
}
