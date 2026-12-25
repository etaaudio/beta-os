/* Which hold-up makes rx/eta.c end a stream? 192 kHz, 32 bit, USB blocks of 125 us, one hold-up a second. SPDX-License-Identifier: MIT */
#include "../../../lyte-os/rx/eta.c"
#include <stdio.h>
#include <assert.h>
void rx_send(const rx_addr *to, const uint8_t *b, size_t n) { (void)to; (void)b; (void)n; }
bool rx_output(eta_format f, uint32_t rate) { (void)f; (void)rate; return true; }
static const rx_addr pc = { { 0xfe, 0x80, [15] = 1 }, 2, 5000 };
static uint8_t m[ETA_MAX_PACKET];
#define PUT(t,p,n) eta_ctrl_add_tlv(m, sizeof m, (t), (p), (n))
static void post(uint64_t now) { rx_packet(m, (size_t)eta_ctrl_finish(m), &pc, now); }
enum { SENDER, PATH, PI, SLOWER };   /* who stands still; SLOWER: every packet takes longer from then on, for half a second */
typedef struct { uint64_t at, pos; uint16_t n; } pk;
static pk q[1 << 16];
/* returns ms until the stream ended after the first hold-up, -1: it didn't */
static double run(unsigned buf_us, unsigned cyc, int who, double hold_ms, unsigned *gaps, unsigned *late)
{
    static const rx_format fm[] = { { ETA_FMT_S32_LE, 192000 } };
    static const uint8_t id[16] = { 9 };
    static uint8_t o[24 * 8];
    uint8_t v = 1, who_[16] = { 1 }, g[2], ra[4], mp[2], cy[2], f = ETA_FMT_S32_LE, ppc = 1;
    memset(&r, 0, sizeof r);
    rx_init("x", 20, id, 1, 1452); rx_dac("d", fm, 1); rx_fast(buf_us); rx_blocks(125);
    eta_ctrl_begin(m, sizeof m, ETA_T_HELLO, 7); PUT(ETA_TAG_VERSIONS, &v, 1); PUT(ETA_TAG_DEVICE_ID, who_, 16); PUT(ETA_TAG_HOST_ID, who_, 16); post(1);
    eta_put16(g, 5); eta_put32(ra, 192000); eta_put16(mp, 1452); eta_put16(cy, (uint16_t)cyc);
    eta_ctrl_begin(m, sizeof m, ETA_T_OPEN, 7); PUT(ETA_TAG_GENERATION, g, 2); PUT(ETA_TAG_FORMAT, &f, 1); PUT(ETA_TAG_RATE, ra, 4); PUT(ETA_TAG_MAX_PACKET, mp, 2); PUT(ETA_TAG_PACKETS_PER_CYCLE, &ppc, 1); PUT(ETA_TAG_CYCLE_US, cy, 2); post(2);
    assert(r.open);
    uint64_t H = (uint64_t)(hold_ms * 1e6), T0 = 1000 * MS, sent = 0, end = 0; unsigned dry = 0, a = 0, z = 0, most = 60; bool ran = false;
    for (uint64_t now = 20 * MS; now < 3000 * MS; now += 25000) {
        bool held = now >= T0 && now < T0 + H;
        if ((now / 1000) % cyc == 0 && !(who == SENDER && held)) {
            uint64_t due = (now - 20 * MS) * 192 / 1000000; uint64_t k = due - sent; if (k > 178) k = 178;
            uint64_t at = now + 200000;
            if (who == PATH && at >= T0 && at < T0 + H) at = T0 + H;
            if (who == SLOWER && now >= T0 && now < T0 + 500 * MS) at += H;
            if (z != a && at < q[(uint16_t)(z - 1)].at) at = q[(uint16_t)(z - 1)].at;
            if (k) { q[(uint16_t)z++] = (pk){ at, sent, (uint16_t)k }; sent += k; }
        }
        if (who == PI && held) continue;
        for (int k = 0; k < 64 && a != z && q[(uint16_t)a].at <= now; k++, a++) {
            pk *p = &q[(uint16_t)a]; eta_audio_hdr h = { 5, p->n, 0, 0, p->pos };
            memset(m, 1, sizeof m); eta_audio_hdr_write(m, &h); rx_packet(m, 24u + 8u * p->n, &pc, now);
        }
        for (;;) {
            uint64_t left = end > now ? end - now : 0;
            if (left > (uint64_t)(most - 1) * 125000 || !rx_take(o, 24, (int64_t)left)) break;
            if (!left) dry += ran;
            ran = true; end = (left ? end : now) + 125000;
        }
        rx_tick(now, end > now ? (int64_t)(end - now) : 0, dry);
        if (!r.open) { *gaps = r.c[C_GAPS]; *late = r.c[C_LATE]; return (double)(now - T0) / 1e6; }
    }
    *gaps = r.c[C_GAPS]; *late = r.c[C_LATE];
    return -1;
}
int main(void)
{
    static const char *name[] = { "sender stands still", "path holds, then a burst", "Pi stands still", "path slower for 0.5 s" };
    static const unsigned b[] = { 2000, 3000, 5000, 10000, 20000 }, c[] = { 125, 250, 500 };
    static const double hold[] = { .5, 1, 1.5, 2, 3, 4, 5, 6, 8, 10, 15, 20, 25, 30, 40, 60, 100, 200 };
    for (int w = 0; w < 4; w++) { printf("%s\n", name[w]);
        for (int i = 0; i < 5; i++) for (int j = 0; j < 3; j++) {
            printf("  %2u ms / %.3f ms: ", b[i] / 1000, c[j] / 1000.);
            for (int k = 0; k < 18; k++) { unsigned g, l; double e = run(b[i], c[j], w, hold[k], &g, &l); if (e >= 0) printf(" %g:END%.0f(l%u)", hold[k], e, l); else if (g) printf(" %g:g%u", hold[k], g); else printf(" %g:-", hold[k]); }
            puts(""); } }
}
