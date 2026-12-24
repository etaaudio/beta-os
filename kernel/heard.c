/* What the DAC was given, against what ETA's sender sent (its test signal), frame by frame: heard <48 kHz 16 bit stereo wav> <seed> [first byte] [end].
 * A line for each stream; 8 ms of silence ends one. "from 0": from the stream's very start.   SPDX-License-Identifier: MIT */
#include "eta_testsignal.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LONGEST = 48000 * 300, LOOK = 8, END = 384 };

int main(int argc, char **argv)
{
    static uint32_t ref[LONGEST + LOOK];
    if (argc < 3) return 2;
    eta_ts ts = { strtoull(argv[2], NULL, 0), 0, 16 };
    FILE *f = fopen(argv[1], "rb");
    if (!f || eta_ts_fill(&ts, ETA_FMT_S16_LE, 0, LONGEST + LOOK, (uint8_t *)ref)) { printf("can't read %s\n", argv[1]); return 2; }
    long from = argc > 3 ? atol(argv[3]) : 44, end;
    if (from < 44) from = 44;
    from -= (from - 44) % 4;
    fseek(f, 0, SEEK_END);
    end = ftell(f);
    if (argc > 4 && atol(argv[4]) < end) end = atol(argv[4]);
    size_t n = end > from ? (size_t)(end - from) / 4 : 0;
    uint32_t *w = calloc(n + LOOK, 4);
    fseek(f, from, SEEK_SET);
    if (!w || fread(w, 4, n, f) != n) { printf("can't read it all\n"); return 2; }
    fclose(f);

    unsigned looks = 0, streams = 0;
    for (size_t i = 0; i < n;) {
        while (i < n && !w[i]) i++;
        if (i >= n) break;
        size_t began = i, p = 0, start = 0, right = 0, wrong = 0, silent = 0, jumps = 0;
        bool placed = false;
        while (i < n) {
            if (placed && p < LONGEST && w[i] == ref[p]) { right++; i++; p++; continue; }
            if (!w[i]) {
                size_t z = 1;
                while (i + z < n && !w[i + z]) z++;
                if (z >= END || i + z >= n) { i += z; break; }
                silent += z; i += z; p += z;
                continue;
            }
            size_t q = LONGEST;   /* not what should come next: does another part of the signal go on here? */
            if (looks < 3000 && i + LOOK <= n) for (looks++, q = 0; q < LONGEST && (ref[q] != w[i] || memcmp(ref + q, w + i, LOOK * 4)); q++) {}
            if (q < LONGEST) {
                if (placed) jumps++; else start = q;
                placed = true;
                p = q;
            } else { wrong++; i++; p++; }
        }
        printf("stream at %.2f s: from %zu, %zu frames, %zu wrong, %zu silent inside, %zu jumps\n", (double)began / 48000, start, right, wrong, silent, jumps);
        streams++;
    }
    printf("%u streams in %.1f s\n", streams, (double)n / 48000);
    return 0;
}
