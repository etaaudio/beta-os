/* How long ETA's sound rules take, a send cycle in and out: 192 kHz, 32 bit, 0.5 ms, 20 ms of buffer. Checks every sample.   SPDX-License-Identifier: MIT */
#include "../lyte-os/rx/eta.h"
#include "../lyte-os/eta-protocol/common/eta_timeline.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { RATE = 192000, BPF = 8, N = RATE / 2000, BATCH = 40, ROUNDS = 5000 };
static const rx_addr pc = { { 0xfe, 0x80, [15] = 1 }, 2, 5000 };
static uint8_t m[ETA_MAX_PACKET], in[BATCH][24 + N * BPF], out[BATCH][N * BPF];
static int opened;

void rx_send(const rx_addr *to, const uint8_t *b, size_t n) { (void)to; (void)n; opened |= b[3] == ETA_T_OPEN_OK; }
bool rx_output(eta_format f, uint32_t rate) { (void)f; (void)rate; return true; }

static uint64_t ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec; }
#define PUT(tag, p, n) eta_ctrl_add_tlv(m, sizeof m, (tag), (p), (n))
static void post(void) { rx_packet(m, (size_t)eta_ctrl_finish(m), &pc, 0); }

int main(void)
{
    static const uint8_t id[16] = { 9 };
    static const rx_format f = { ETA_FMT_S32_LE, RATE };
    uint8_t v = 1, who[16] = { 1 }, g[2], ra[4], mp[2], cy[2], ppc = eta_packets_per_cycle(RATE, BPF, 1452 - ETA_AUDIO_HDR, 500), fmt = ETA_FMT_S32_LE;
    rx_init("bench", 20, id, 1, 1452);
    rx_dac("bench", &f, 1);
    eta_ctrl_begin(m, sizeof m, ETA_T_HELLO, 7);
    PUT(ETA_TAG_VERSIONS, &v, 1); PUT(ETA_TAG_DEVICE_ID, who, 16);
    post();
    eta_put16(g, 5); eta_put32(ra, RATE); eta_put16(mp, 1452); eta_put16(cy, 500);
    eta_ctrl_begin(m, sizeof m, ETA_T_OPEN, 7);
    PUT(ETA_TAG_GENERATION, g, 2); PUT(ETA_TAG_FORMAT, &fmt, 1); PUT(ETA_TAG_RATE, ra, 4); PUT(ETA_TAG_MAX_PACKET, mp, 2);
    PUT(ETA_TAG_PACKETS_PER_CYCLE, &ppc, 1); PUT(ETA_TAG_CYCLE_US, cy, 2);
    post();
    if (!opened) { puts("FAIL not opened"); return 1; }

    uint64_t pos = 0, next = 0, spent = 0;
    for (int round = 0; round < ROUNDS; round++) {
        for (int i = 0; i < BATCH; i++, pos += N) {
            eta_audio_hdr h = { 5, N, 0, 0, pos };
            eta_audio_hdr_write(in[i], &h);
            for (unsigned k = 0; k < N; k++) eta_put64(in[i] + 24 + k * BPF, (pos + k + 1) * 0x9e3779b97f4a7c15u);   /* never 0 */
        }
        memset(out, 0, sizeof out);
        uint64_t t = ns();
        for (int i = 0; i < BATCH; i++) rx_packet(in[i], sizeof in[i], &pc, (uint64_t)round);
        for (int i = 0; i < BATCH; i++) if (!rx_take(out[i], N, 10000000)) { puts("FAIL nothing to take"); return 1; }
        spent += ns() - t;
        for (unsigned k = 0; k < BATCH * N; k++) {
            uint64_t s = eta_get64(out[0] + k * BPF);
            if (!s && !next) continue;   /* the silence before the first sound */
            if (s != ++next * 0x9e3779b97f4a7c15u) { printf("FAIL sample %llu is wrong\n", (unsigned long long)next); return 1; }
        }
    }
    if (next < pos - RATE / 20) { puts("FAIL too little came out"); return 1; }
    printf("%.1f\n", (double)spent / ROUNDS / BATCH);
}
