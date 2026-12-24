/* Writing to the SD card, for card.c and music.c.   SPDX-License-Identifier: MIT */
#include <sys/mount.h>
#include <sys/uio.h>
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

static void messages(const char *until)
{
    /* the system's own messages, without the numbers that name this Pi or this card */
    size_t n = 0;
    sysctlbyname("kern.msgbuf", NULL, &n, NULL, 0);
    char *log = calloc(1, n + 1);
    if (out && log && !sysctlbyname("kern.msgbuf", log, &n, NULL, 0)) {
        fprintf(out, "\n#### messages\n");
        for (char *p = strtok(log, "\n"); p && strcmp(p, until); p = strtok(NULL, "\n"))
            if (!strcasestr(p, "address") && !strstr(p, " SN ") && !strcasestr(p, "serial")) fprintf(out, "%s\n", p);
    }
}
