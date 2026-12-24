/* First program for trying a kernel: says what it uses and plays silence to the emulator's DAC.   SPDX-License-Identifier: MIT */
#include <sys/param.h>
#include <sys/cpuset.h>
#include <sys/reboot.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
    static const struct { const char *name; int core; char *args[8]; } ways[] = {   /* core -1: anywhere */
        { "sleeping, anywhere", -1, { "play", "-e", "-s", "10", "-n5" } },
        { "busy, on core 1", 1, { "play", "-e", "-s", "10", "-n5", "-w" } },
        /* from here USB is on core 0 */
        { "busy, on core 1", 1, { "play", "-e", "-s", "10", "-n5", "-w" } },
        { "busy, on core 1, pieces of 10 ms", 1, { "play", "-e", "-s", "10", "-n2", "-m10", "-w" } },
        { "sleeping, on core 0", 0, { "play", "-e", "-s", "10", "-n5" } },
        { "sleeping, on core 0, pieces of 10 ms", 0, { "play", "-e", "-s", "10", "-n2", "-m10" } },
    };
    for (int r = 0; r < 14; r++) {
        int w = r < 2 ? r : 2 + (r - 2) % 4, st;
        if (r == 2) usb_on_core_0();
        pid_t c = fork();
        if (!c) {
            cpuset_t s; CPU_ZERO(&s); CPU_SET(ways[w].core < 0 ? 0 : ways[w].core, &s);
            if (ways[w].core >= 0 && cpuset_setaffinity(CPU_LEVEL_WHICH, CPU_WHICH_PID, -1, sizeof s, &s)) printf("FAIL not on core %d\n", ways[w].core);
            printf("== %s\n", ways[w].name);
            execv("/play", ways[w].args);
            _exit(127);
        }
        waitpid(c, &st, 0);
    }
    printf("THE END\n");
    sleep(1);
    reboot(RB_POWEROFF);
    for (;;) pause();
}
