/* Test cards only (-DSOUNDS): writes down every stretch of sound handed to USB, how long and how loud, so nobody has to count notes. Printed for
 * RESULTS.TXT; the newest also stand in ETA, where the interrupts by source are otherwise.   SPDX-License-Identifier: MIT */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static struct { uint64_t sound, quiet, before; uint32_t peak; unsigned n; char last[65], numbers[65]; } snd;
enum { SOUNDS_MOST = 2000 };   /* lines, or a long evening of music would fill the card */

static void sounds(const uint8_t *p, uint32_t frames, unsigned bytes, uint32_t rate)
{
    for (uint32_t i = 0; i < frames; i++) {
        uint32_t top = 0;
        for (int c = 0; c < 2; c++, p += bytes) {
            uint32_t v = 0;
            memcpy((uint8_t *)&v + 4 - bytes, p, bytes);   /* to the top of 32 bits */
            v = v >> 31 ? 0u - v : v;
            if (v > top) top = v;
        }
        if (top) {
            if (!snd.sound) { snd.before = snd.quiet; snd.peak = 0; }
            snd.sound += snd.sound ? snd.quiet + 1 : 1;
            snd.quiet = 0;
            if (top > snd.peak) snd.peak = top;
        } else if (++snd.quiet >= rate / 100 && snd.sound) {   /* 10 ms of exact zeros end it */
            char one[32], all[sizeof snd.last];
            double ms = (double)snd.sound * 1000 / rate, db = 20 * log10(snd.peak / 2147483648.);
            if (snd.n++ < SOUNDS_MOST) printf("sound %u: %.0f ms, peak %.1f dB, after %.0f ms of zeros\n", snd.n, ms, db, (double)snd.before * 1000 / rate);
            int k = snprintf(one, sizeof one, "%u:%.0fms%.0fdB", snd.n, ms, db);
            snprintf(all, sizeof all, "%s%s%.*s", one, *snd.last ? "," : "", (int)sizeof all - 2 - k, snd.last);
            memcpy(snd.last, all, sizeof all);
            snd.sound = 0;
        }
    }
}
