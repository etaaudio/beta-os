/* Two places on the card for the system, /boot/a and /boot/b. "Try once" is nextboot.conf on the card's small second partition: FreeBSD's loader
 * takes its settings for one start and turns YES into NO first. "Usual" is /boot/loader.conf.local. Both are 512 bytes and are overwritten in
 * place, so no file system ever changes.   SPDX-License-Identifier: MIT */
#include <sys/stat.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

enum { SECTOR = 512, ONCE_ROOM = 1 << 20, PIECE = 32768 };
#define ONCE_DISK "/dev/mmcsd0s2"
#define USUAL_FILE "/card/boot/loader.conf.local"

static void fill(char *b, const char *text)   /* the rest is a remark */
{
    size_t n = strlen(text);
    memset(b, '#', SECTOR);
    memcpy(b, text, n);
    b[SECTOR - 1] = '\n';
}

static bool overwrite(int fd, off_t at, const char *b)
{
    char back[SECTOR];
    return pwrite(fd, b, SECTOR, at) == SECTOR && (fsync(fd), pread(fd, back, SECTOR, at) == SECTOR) && !memcmp(b, back, SECTOR);
}

static off_t once_at(int fd, char *b)   /* where nextboot.conf lies: the one sector that begins like it. -1: none, or more than one */
{
    static char all[ONCE_ROOM];
    off_t at = -1;
    for (int i = 0; i < ONCE_ROOM; i += PIECE) if (pread(fd, all + i, PIECE, i) != PIECE) return -1;   /* 1 MB at once: QEMU's SD card gets stuck */
    for (int i = 0; i < ONCE_ROOM; i += SECTOR) if (!memcmp(all + i, "nextboot_enable=\"", 17)) { if (at >= 0) return -1; at = i; }
    if (at >= 0) memcpy(b, all + at, SECTOR);
    return at;
}

static int once_set(void)   /* 1: the next start is a trial, 0: it isn't, -1: can't say */
{
    char b[SECTOR];
    int fd = open(ONCE_DISK, O_RDONLY | O_CLOEXEC);
    off_t at = fd < 0 ? -1 : once_at(fd, b);
    if (fd >= 0) close(fd);
    return at < 0 ? -1 : !memcmp(b + 17, "YES\"", 4);
}

static bool try_once(char place, const char *how)   /* the system there gets the next start, and sees `how` as eta_trial */
{
    char b[SECTOR], t[128];
    int fd = open(ONCE_DISK, O_RDWR | O_CLOEXEC);
    off_t at = fd < 0 ? -1 : once_at(fd, b);
    snprintf(t, sizeof t, "nextboot_enable=\"YES\"\nkernel=\"%c\"\neta_trial=\"%s\"\n", place, how);
    fill(b, t);
    bool ok = at >= 0 && overwrite(fd, at, b);
    if (fd >= 0) close(fd);
    return ok;
}

static bool make_usual(char place)
{
    char b[SECTOR], t[32];
    struct stat st;
    int fd = open(USUAL_FILE, O_RDWR | O_CLOEXEC);
    snprintf(t, sizeof t, "kernel=\"%c\"\n", place);
    fill(b, t);
    bool ok = fd >= 0 && !fstat(fd, &st) && st.st_size == SECTOR && overwrite(fd, 0, b);
    if (fd >= 0) close(fd);
    return ok;
}
