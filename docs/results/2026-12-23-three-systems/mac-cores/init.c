/* first program: plays the safe preset sleeping and busy, alone and with every other core loaded; counts interrupts per core */
#define _GNU_SOURCE
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
static void count(unsigned long *n, int cores)   /* all but the USB chip's: the emulator makes those itself */
{
    char b[1024]; FILE *f = fopen("/proc/interrupts", "r");
    memset(n, 0, 8 * sizeof *n);
    for (int first = 1; f && fgets(b, sizeof b, f); first = 0) {
        char *p = strchr(b, ':'), *e;
        if (first || !p || strstr(b, "xhci") || strstr(b, "Err:")) continue;
        p++;
        for (int c = 0; c < cores; c++, p = e) { unsigned long v = strtoul(p, &e, 10); if (e == p) break; n[c] += v; }
    }
    if (f) fclose(f);
}
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
int main(void)
{
    mount("proc", "/proc", "proc", 0, NULL); mount("dev", "/dev", "devtmpfs", 0, NULL); mount("sys", "/sys", "sysfs", 0, NULL);
    char line[512] = ""; FILE *f = fopen("/proc/cmdline", "r"); if (f) { if (!fgets(line, sizeof line, f)) line[0] = 0; fclose(f); }
    int own = strstr(line, "isolcpus=1") != NULL, cores = (int)sysconf(_SC_NPROCESSORS_ONLN);
    printf("CORES %d, own core for sound: %s\n", cores, own ? "yes" : "no"); sleep(5);
    for (int load = 0; load < 2; load++) for (int busy = 0; busy < 2; busy++) {
        pid_t l[8]; int nl = load ? (cores > 1 ? cores - 1 : 1) : 0;
        for (int i = 0; i < nl; i++) if (!(l[i] = fork())) for (static volatile char m[1 << 20];;) { for (unsigned k = 0; k < sizeof m; k += 64) m[k]++; syscall(SYS_getppid); }
        usleep(300000);
        printf("== %s %s\n", busy ? "busy" : "sleeping", load ? "loaded" : "quiet"); fflush(stdout);
        unsigned long a[8], b[8]; count(a, cores); double t = now();
        pid_t p = fork();
        if (!p) {
            if (own) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(1, &s); if (sched_setaffinity(0, sizeof s, &s)) printf("NOT PINNED\n"); }
            execl("/play", "p", "-e", "-n", "5", "-s", "10", busy ? "-w" : NULL, NULL); _exit(1);
        }
        int st; waitpid(p, &st, 0);
        count(b, cores); t = now() - t; printf("percore:"); for (int c = 0; c < cores; c++) printf(" %.0f", (b[c] - a[c]) / t); printf("\n");
        for (int i = 0; i < nl; i++) { kill(l[i], SIGKILL); waitpid(l[i], &st, 0); }
    }
    printf("THE END\n"); fflush(stdout); sleep(1); reboot(RB_POWER_OFF); for (;;) pause();
}
