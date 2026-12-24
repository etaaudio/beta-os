/* First program on the test card: plays to the DAC with and without our changes, has the user pull its plug twice, and leaves the
 * answers in RESULTS.TXT on the part of the card a Mac or PC can read.   SPDX-License-Identifier: MIT */
#include "first.h"
#include <sys/mount.h>
#include <sys/uio.h>
#include <glob.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>

static FILE *out;
static bool emulator;

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }

static void say(const char *f, ...)
{
    va_list a;
    va_start(a, f); vprintf(f, a); va_end(a);
    if (out) { va_start(a, f); vfprintf(out, f, a); va_end(a); }
}

static void keep(void) { if (out) { fflush(out); fsync(fileno(out)); } sync(); }

static bool mount_card(const char *dev)
{
    const char *o[] = { "fstype", "msdosfs", "fspath", "/card", "from", dev };
    struct iovec v[6];
    for (int i = 0; i < 6; i++) v[i] = (struct iovec){ (void *)(uintptr_t)o[i], strlen(o[i]) + 1 };
    return !nmount(v, 6, MNT_NOATIME);
}

static unsigned devices(void)   /* on USB, hubs too */
{
    glob_t g;
    unsigned n = glob("/dev/ugen*.*", 0, NULL, &g) ? 0 : (unsigned)g.gl_pathc;
    globfree(&g);
    return n;
}

static void memory(void)
{
    long page = getpagesize() / 1024;
    say("memory: free %ld KB, held by the kernel %ld KB\n", num("vm.stats.vm.v_free_count") * page, num("vm.stats.vm.v_wire_count") * page);
}

/* Runs the player on core 1 and notes what it says. 0: clean. -1: it never ended. */
static int play(const char *options, int seconds)
{
    char line[128], secs[8], *argv[24] = { "play" };
    int argc = 1, fd[2], st = 0;
    snprintf(line, sizeof line, "%s", options);
    snprintf(secs, sizeof secs, "%d", seconds);
    for (char *p = strtok(line, " "); p; p = strtok(NULL, " ")) argv[argc++] = p;
    argv[argc++] = "-s"; argv[argc++] = secs;
    if (emulator) argv[argc++] = "-e";
    keep();
    sleep(1);   /* the card is quiet again */
    if (pipe(fd)) return 1;
    pid_t c = fork();
    if (!c) {
        dup2(fd[1], 1); dup2(fd[1], 2); close(fd[0]); close(fd[1]);
        on_core(1);
        execv("/play", argv);
        _exit(127);
    }
    close(fd[1]);
    double end = now() + seconds + 20;
    char b[513];
    for (bool open = true;;) {
        struct pollfd p = { open ? fd[0] : -1, POLLIN, 0 };
        if (poll(&p, 1, 200) > 0) {
            ssize_t n = read(fd[0], b, sizeof b - 1);
            if (n > 0) { b[n] = 0; say("%s", b); } else open = false;
        }
        if (waitpid(c, &st, WNOHANG) == c) { if (!open) break; while (open) { ssize_t n = read(fd[0], b, sizeof b - 1); if (n <= 0) break; b[n] = 0; say("%s", b); } break; }
        if (now() > end) { say("STUCK: the player never ended\n"); kill(c, SIGKILL); st = -1; break; }
    }
    close(fd[0]);
    keep();
    return st;
}

static bool wait_for(bool there, unsigned all, double limit)
{
    for (double end = now() + limit; now() < end; usleep(50000)) if ((devices() >= all) == there) return true;
    return false;
}

static void unplug(int seconds)
{
    unsigned all = devices();
    say("\n#### NOW: pull the DAC's plug for %d seconds\n", seconds);
    int st = play("-t -f 880 -w -n 5", 60);
    if (!st) { say("nobody pulled the plug\n"); return; }
    if (!wait_for(false, all, 15)) { say("STUCK: the player stopped, but the DAC is still in the system's list\n"); return; }
    double left = now();
    say("the DAC is gone\n");
    keep();
    if (!wait_for(true, all, 150)) { say("STUCK: no DAC for 150 seconds\n"); return; }
    double back = now();
    say("the DAC is back after %.1f s\n", back - left);
    for (int i = 0; i < 5 && (st = play("-t -w -n 5", 10)) > 0; i++) ;
    say(st ? "STUCK: no clean sound after the DAC came back\n" : "SOUND IS BACK, clean, %.0f s after the DAC\n", now() - back - 10);
    memory();
}

int main(void)
{
    int fd = open("/dev/console", O_RDWR);
    for (int i = 0; i < 3; i++) dup2(fd, i);
    setvbuf(stdout, NULL, _IOLBF, 0);
    for (int i = 0; i < 40 && !mount_card("/dev/mmcsd0s1"); i++) usleep(500000);
    out = fopen("/card/RESULTS.TXT", "a");
    char v[256] = "", m[128] = ""; size_t n = sizeof v - 1;
    sysctlbyname("kern.ident", v, &n, NULL, 0); n = sizeof m - 1;
    sysctlbyname("hw.fdt.model", m, &n, NULL, 0);
    emulator = strstr(m, "dummy-virt") != NULL;
    say("BETA OS, test 2: our small kernel\n%s, kernel %s, clock %ld, cores %ld, started in %.0f s\n%s", m, v, num("kern.hz"), num("hw.ncpu"), now(), out ? "" : "FAIL can't write to the card\n");
    keep();
    sleep(8);   /* the DAC shows up */
    usb_on_core_0();
    on_core(0);
    memory();
    /* the same player and the safe preset, 20 ms, each time; only the two switches change. The first with a tone: does it work at all? */
    static const struct { const char *name; int collect, quiet; const char *options; int seconds; } ways[] = {
        { "as FreeBSD does it, with a tone", 0, -1, "-t -n 5", 10 }, { "never sleeping", 0, -1, "-w -n 5", 10 },
        { "collects its own USB", 1, -1, "-w -n 5", 10 }, { "no clock on its core", 0, 1, "-w -n 5", 10 }, { "both", 1, 1, "-w -n 5", 60 },
    };
    for (unsigned w = 0; w < sizeof ways / sizeof *ways; w++) {
        say("\n== %s\n", ways[w].name);
        if (!set("hw.usb.owner_collects", ways[w].collect) || !set("kern.eventtimer.quietcpu", ways[w].quiet)
            || !set("kern.timecounter.alloweddeviation", ways[w].quiet < 0 ? 5 : 0)) say("FAIL no such switch\n");
        play(ways[w].options, ways[w].seconds);
    }
    memory();
    unplug(3);
    unplug(30);
    /* the system's own messages, without the numbers that name this Pi or this card */
    n = 0;
    sysctlbyname("kern.msgbuf", NULL, &n, NULL, 0);
    char *log = calloc(1, n + 1);
    if (out && log && !sysctlbyname("kern.msgbuf", log, &n, NULL, 0)) {
        fprintf(out, "\n#### messages\n");
        for (char *p = strtok(log, "\n"); p && strcmp(p, "BETA OS, test 2: our small kernel"); p = strtok(NULL, "\n"))
            if (!strcasestr(p, "address") && !strstr(p, " SN ") && !strcasestr(p, "serial")) fprintf(out, "%s\n", p);
    }
    say("THE END\n");
    keep();
    if (out) fclose(out);
    unmount("/card", 0);
    sleep(1);
    if (emulator) reboot(RB_POWEROFF);
    for (;;) pause();
}
