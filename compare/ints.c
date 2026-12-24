/* Counts interrupts per core while a program runs. Linux only.   SPDX-License-Identifier: MIT
 *   ints CORE NAME PROGRAM...   the program alone on CORE (-1: anywhere)
 * As the first program (cores.sh) it plays the safe preset four ways: sleeping or busy, the other cores idle or loaded. */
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

enum { CLOCK, BETWEEN, USB, OTHER, KINDS, CORES = 8 };
static const char *const kind[] = { "clock", "between cores", "USB", "other" };
typedef unsigned long table[KINDS][CORES];

static void count(table n)
{
    char b[4096];
    int cores = 0;
    FILE *f = fopen("/proc/interrupts", "r");
    memset(n, 0, sizeof(table));
    if (!f || !fgets(b, sizeof b, f)) { printf("FAIL no /proc/interrupts\n"); exit(1); }
    for (char *p = b; (p = strstr(p, "CPU")); p += 3) cores++;
    while (fgets(b, sizeof b, f)) {
        char *p = strchr(b, ':'), *e;
        if (!p || strstr(b, "Err:")) continue;
        int k = strstr(b, "arch_timer") ? CLOCK : strstr(b, "IPI") ? BETWEEN : strstr(b, "xhci") ? USB : OTHER;
        p++;
        for (int c = 0; c < cores && c < CORES; c++, p = e) { unsigned long v = strtoul(p, &e, 10); if (e == p) break; n[k][c] += v; }
    }
    fclose(f);
}

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }

static void measure(int core, const char *name, char *const *program)
{
    table a, b;
    int st, cores = (int)sysconf(_SC_NPROCESSORS_ONLN);
    printf("== %s\n", name); fflush(stdout);
    count(a);
    double t = now();
    pid_t p = fork();
    if (!p) {
        cpu_set_t s; CPU_ZERO(&s); CPU_SET(core < 0 ? 0 : core, &s);
        if (core >= 0 && sched_setaffinity(0, sizeof s, &s)) { printf("FAIL not on core %d\n", core); fflush(stdout); }
        execvp(program[0], program); _exit(127);
    }
    waitpid(p, &st, 0);
    count(b);
    t = now() - t;
    for (int k = 0; k < KINDS; k++) {
        printf("%s, per core:", kind[k]);
        for (int c = 0; c < cores && c < CORES; c++) printf(" %.1f", (double)(b[k][c] - a[k][c]) / t);
        printf("\n");
    }
    printf("ended with %d\n\n", WIFEXITED(st) ? WEXITSTATUS(st) : -1); fflush(stdout);
}

static void work(void)
{
    static volatile char m[1 << 20];
    for (;;) { for (unsigned k = 0; k < sizeof m; k += 64) m[k]++; syscall(SYS_getppid); }
}

int main(int argc, char **argv)
{
    if (getpid() != 1) {
        if (argc < 4) return 2;
        measure(atoi(argv[1]), argv[2], argv + 3);
        return 0;
    }
    mount("proc", "/proc", "proc", 0, NULL); mount("dev", "/dev", "devtmpfs", 0, NULL); mount("sys", "/sys", "sysfs", 0, NULL);
    char line[1024] = "";
    FILE *f = fopen("/proc/cmdline", "r");
    if (f) { if (!fgets(line, sizeof line, f)) line[0] = 0; fclose(f); }
    int own = strstr(line, "isolcpus=1") != NULL, cores = (int)sysconf(_SC_NPROCESSORS_ONLN);
    printf("cores %d, one for sound alone: %s\n", cores, own ? "yes" : "no");
    sleep(5);   /* the USB device shows up */
    for (int load = 0; load < 2; load++) for (int busy = 0; busy < 2; busy++) {
        pid_t l[CORES];
        int nl = load ? (cores > 1 ? cores - 1 : 1) : 0;
        for (int i = 0; i < nl; i++) if (!(l[i] = fork())) work();
        char name[64];
        snprintf(name, sizeof name, "%s, other cores %s", busy ? "busy" : "sleeping", load ? "loaded" : "idle");
        char *play[] = { "/play", "-e", "-n", "5", "-s", "10", busy ? "-w" : NULL, NULL };
        measure(own ? 1 : -1, name, play);
        for (int i = 0; i < nl; i++) { kill(l[i], SIGKILL); waitpid(l[i], NULL, 0); }
    }
    printf("THE END\n"); fflush(stdout); sleep(1);
    reboot(RB_POWER_OFF);
    for (;;) pause();
}
