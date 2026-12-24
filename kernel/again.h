/* "Start us again next time": FreeBSD's loader starts our kernel once and turns nextboot.conf's first line from YES to NO. Once we run well, this
 * turns it back. If we don't get that far, the next start is standard FreeBSD.   SPDX-License-Identifier: MIT
 *
 * It writes one sector in place and mounts nothing: a mounted disk is marked "in use" until it is let go, so pulling the power would leave
 * a check to do, and a file system that never opens can't lose anything. make-card.sh notes the place in AGAIN.TXT; the sector is only
 * written if it holds exactly what the loader leaves there. */
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef AGAIN_DISK
#define AGAIN_DISK "/dev/mmcsd0s2"
#define AGAIN_AT "/card/AGAIN.TXT"
#endif

static bool start_us_again(void)   /* true: the next start is ours */
{
    static const char yes[] = "nextboot_enable=\"YES\"\nkernel=\"beta\"\n", no[] = "nextboot_enable=\"NO\" \nkernel=\"beta\"\n";
    static char b[512], back[512];
    long long at = 0;
    FILE *f = fopen(AGAIN_AT, "r");
    bool ok = f && fscanf(f, "%lld", &at) == 1 && at > 0 && at % (long long)sizeof b == 0;
    if (f) fclose(f);
    int fd = ok ? open(AGAIN_DISK, O_RDWR | O_CLOEXEC) : -1;
    if (fd < 0) return false;
    ok = pread(fd, b, sizeof b, at) == sizeof b;
    if (ok && memcmp(b, yes, sizeof yes - 1)) {   /* else: already */
        ok = !memcmp(b, no, sizeof no - 1);
        if (ok) {
            memcpy(b, yes, sizeof yes - 1);
            ok = pwrite(fd, b, sizeof b, at) == sizeof b && pread(fd, back, sizeof back, at) == sizeof back && !memcmp(b, back, sizeof b);
        }
    }
    return !close(fd) && ok;
}
