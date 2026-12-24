/* Writes a new system into the place on the card that isn't in use, and checks it there. The file keeps its size and its spot, so the card's
 * table of files never changes. After card.h; link with -lmd.   SPDX-License-Identifier: MIT */
#include <sys/param.h>
#include <sys/filio.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <fcntl.h>
#include <sha256.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define CARD_DISK "/dev/mmcsd0s1"
enum { STEP = 65536 };   /* at most this much at once */

static char running_place(void)   /* 'a' or 'b'; '?': this card has no two places */
{
    char f[256] = "";
    size_t n = sizeof f - 1;
    sysctlbyname("kern.bootfile", f, &n, NULL, 0);
    return strstr(f, "/a/") ? 'a' : strstr(f, "/b/") ? 'b' : '?';
}

/* The SHA-256 of the file's first len bytes as they are on the card itself: read past the system's own copy in memory. */
static bool on_card(int fd, size_t len, uint8_t sha[32])
{
    static uint8_t b[STEP] __aligned(4096);
    struct statfs s;
    SHA256_CTX c;
    int disk = open(CARD_DISK, O_RDONLY | O_CLOEXEC);
    bool ok = disk >= 0 && !fstatfs(fd, &s) && s.f_iosize && s.f_iosize <= STEP;
    SHA256_Init(&c);
    for (size_t at = 0; ok && at < len; at += s.f_iosize) {   /* a cluster at a time: they needn't lie together */
        struct fiobmap2_arg m = { .bn = (daddr_t)(at / s.f_iosize) };
        ok = !ioctl(fd, FIOBMAP2, &m) && m.bn > 0 && pread(disk, b, s.f_iosize, m.bn * DEV_BSIZE) == (ssize_t)s.f_iosize;
        if (ok) SHA256_Update(&c, b, MIN(len - at, s.f_iosize));
    }
    SHA256_Final(sha, &c);
    if (disk >= 0) close(disk);
    return ok;
}

/* NULL: it is there, whole. Else what went wrong; the place must not be started then. */
static const char *write_place(char place, const uint8_t *system, size_t len, const uint8_t want[32])
{
    char name[] = "/card/boot/?/kernel";
    uint8_t got[32];
    struct stat st;
    char here = running_place();
    if (here == '?' || (place != 'a' && place != 'b') || place == here) return "not a place to write to";
    name[11] = place;
    int fd = open(name, O_RDWR | O_CLOEXEC);
    const char *why = fd < 0 || fstat(fd, &st) ? "can't open the place" : !len || len > (size_t)st.st_size ? "it doesn't fit" : NULL;
    for (size_t at = 0; !why && at < len;) {
        ssize_t n = pwrite(fd, system + at, MIN(len - at, STEP), (off_t)at);
        if (n <= 0) why = "can't write"; else at += (size_t)n;
    }
    if (!why && fsync(fd)) why = "can't write";
    if (!why && !on_card(fd, len, got)) why = "can't read it back";
    if (!why && memcmp(got, want, sizeof got)) why = "what is on the card is not what was sent";
    if (fd >= 0) close(fd);
    return why;
}
