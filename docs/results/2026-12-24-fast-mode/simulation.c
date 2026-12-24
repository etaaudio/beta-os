/* rx/eta.c as a PC and a DAC see it, in pretend time. SPDX-License-Identifier: MIT */
#include "../../../lyte-os/rx/eta.c"
#include <stdio.h>
#include <stdlib.h>
#undef NDEBUG
#include <assert.h>

static uint8_t got[64][1500];   /* what it sent */
static size_t got_n[64];
static rx_addr got_to[64];
static int ng, outputs;
static bool output_ok = true, takeover;
void rx_send(const rx_addr *to, const uint8_t *b, size_t n)
{
    if (ng == 64) ng = 0;
    assert(n <= 1452 && eta_validate(b, n, 0) == (int)n);
    memcpy(got[ng], b, n); got_n[ng] = n; got_to[ng++] = *to;
}
bool rx_output(eta_format f, uint32_t rate) { (void)f; (void)rate; outputs++; return output_ok; }

static const rx_addr pc = { { 0xfe, 0x80, [15] = 1 }, 2, 5000 }, other = { { 0xfe, 0x80, [15] = 2 }, 2, 5000 };
static uint8_t m[ETA_MAX_PACKET];
static const uint8_t *last(uint8_t type, uint8_t tag)   /* the newest message sent, if it is of this type: one of its fields */
{
    static eta_tlv_index t;
    if (!ng || got[ng - 1][3] != type) return NULL;
    assert(!eta_tlv_index_build(got[ng - 1], got_n[ng - 1], &t));
    return t.v[tag];
}
#define PUT(tag, p, n) eta_ctrl_add_tlv(m, sizeof m, (tag), (p), (n))
static void post(const rx_addr *a, uint64_t now) { rx_packet(m, (size_t)eta_ctrl_finish(m), a, now); }
static void hello(const rx_addr *a, uint8_t who, uint8_t computer, uint64_t now)
{
    uint8_t v = 1, id[16] = { who }, host[16] = { computer };
    eta_ctrl_begin(m, sizeof m, ETA_T_HELLO, 7);
    PUT(ETA_TAG_VERSIONS, &v, 1); PUT(ETA_TAG_DEVICE_ID, id, 16); PUT(ETA_TAG_HOST_ID, host, 16);
    PUT(0x77, "new", 3);   /* an unknown field */
    post(a, now);
}
static void open_as(const rx_addr *a, uint16_t gen, uint8_t f, uint32_t rate, uint8_t ppc, uint16_t cycle, uint64_t now)
{
    uint8_t g[2], ra[4], mp[2], cy[2];
    eta_put16(g, gen); eta_put32(ra, rate); eta_put16(mp, 1452); eta_put16(cy, cycle);
    eta_ctrl_begin(m, sizeof m, ETA_T_OPEN, 7);
    PUT(ETA_TAG_GENERATION, g, 2); PUT(ETA_TAG_FORMAT, &f, 1); PUT(ETA_TAG_RATE, ra, 4); PUT(ETA_TAG_MAX_PACKET, mp, 2);
    PUT(ETA_TAG_PACKETS_PER_CYCLE, &ppc, 1); PUT(ETA_TAG_CYCLE_US, cy, 2);
    if (takeover) PUT(ETA_TAG_TAKEOVER, NULL, 0);
    post(a, now);
}
static void close_as(uint16_t gen, uint64_t now)
{
    uint8_t g[2];
    eta_put16(g, gen);
    eta_ctrl_begin(m, sizeof m, ETA_T_CLOSE, 7);
    PUT(ETA_TAG_GENERATION, g, 2);
    post(&pc, now);
}
/* Frame p of the pretend music is p + 1, so silence (0) stands out. 16 bit stereo: one 32-bit word. */
static void sound(const rx_addr *a, uint16_t gen, uint64_t pos, uint16_t n, uint64_t now)
{
    eta_audio_hdr h = { gen, n, 0, 0, pos };
    eta_audio_hdr_write(m, &h);
    for (uint32_t i = 0; i < n; i++) eta_put32(m + 24 + 4 * i, (uint32_t)(pos + i + 1));
    rx_packet(m, 24u + 4u * n, a, now);
}
static const rx_format fm[] = { { ETA_FMT_S16_LE, 48000 }, { ETA_FMT_S32_LE, 44100 } };
static uint16_t code(void) { const uint8_t *v = last(ETA_T_ERROR, ETA_TAG_ERROR_CODE); return v ? eta_get16(v) : 0; }
static void fresh(unsigned buffer)
{
    static const uint8_t id[16] = { 9 };
    rx_init("Desk", buffer, id, 1, 1452);
    rx_dac("Eitr", fm, 2);
    ng = 0;
}

/* The PC sends 1 ms of sound a ms, stops for `pause` ms at `at`, then catches up. The Pi wakes every 10 ms, plus when
 * the queue is nearly out. lose: 1 in this many packets never arrives. Returns gaps; checks every frame played. */
static struct { uint32_t gaps, late; double level; unsigned wakes; uint64_t heard, silent; } res;
static void play(unsigned buffer, int at, int pause, int lose, int phase_us)
{
    fresh(buffer);
    hello(&pc, 1, 1, 0);
    open_as(&pc, 5, ETA_FMT_S16_LE, 48000, 1, 1000, 0);
    assert(last(ETA_T_OPEN_OK, ETA_TAG_GENERATION));
    memset(&res, 0, sizeof res);
    double t = 0, end_ms = 600, queued_to = (double)quiet_ns() / 1e6, levels = 0;   /* ms; queued_to: when the DAC would run out */
    double usb = phase_us / 1000.0;
    uint64_t sent = 0, next = 0;
    int nl = 0, k = 0;
    double pc_t = 3.3;
    bool begun = false;
    srand(3);
    while (t < end_ms) {
        double wake = queued_to - 3.0;
        if (usb < wake) { wake = usb; usb += 10; }
        t = wake > t ? wake : t;
        t += .15;   /* it always wakes a little late */
        res.wakes++;
        uint64_t now = (uint64_t)(t * 1e6);
        for (; pc_t <= t - .2; pc_t += 1) {
            if (pc_t >= at && pc_t < at + pause) continue;
            uint64_t due = (uint64_t)(pc_t - 3.3 + 1.0001) * 48;   /* all it owes, in packets of up to 4 ms */
            while (sent < due) {
                uint16_t n = due - sent > 192 ? 192 : (uint16_t)(due - sent);
                if (!lose || k++ % lose != lose - 1) sound(&pc, 5, sent, n, now);
                sent += n;
            }
        }
        uint8_t o[48 * 4];
        for (int i = 0; i < 32; i++) {
            memset(o, 0, sizeof o);
            if (queued_to - t > 31 || !rx_take(o, 48, (int64_t)((queued_to - t) * 1e6))) break;
            for (int j = 0; j < 48; j++) {
                uint32_t v = eta_get32(o + 4 * j);
                if (v) { assert(v == next + 1); begun = true; res.heard++; }   /* in its place, once, unchanged */
                else if (begun) res.silent++;
                if (begun) next++;
            }
            if (begun && queued_to < t) assert(!"ran dry");
            queued_to += 1;
        }
        assert(queued_to > t);
        int was = ng;
        rx_tick(now, (int64_t)((queued_to - t) * 1e6), 0);
        if (ng != was && t > buffer + 30 && (t < at || !pause)) {
            const uint8_t *p = last(ETA_T_STATUS, ETA_TAG_PLAYED_POS);
            assert(p && *last(ETA_T_STATUS, ETA_TAG_OUTPUT_RUNNING) == 1);
            levels += ((double)sent - (double)eta_get64(p)) / 48;
            nl++;
        }
    }
    res.gaps = r.c[C_GAPS]; res.late = r.c[C_LATE]; res.level = nl ? levels / nl : 0;
}

/* Fast mode: the PC sends every `cycle` us, each packet up to `late` us late (never out of order); the Pi looks every 20 us and adds
 * pieces of 0.125 ms. After `at` ms the PC says nothing for `pause` ms, then goes on where the time is. */
static void sim(bool isfast, unsigned blk, int most, unsigned buffer_us, uint16_t cycle, unsigned late, int at, int pause)
{
    fresh(buffer_us/1000); if (isfast) rx_fast(buffer_us);
    hello(&pc, 1, 1, 0);
    open_as(&pc, 5, ETA_FMT_S16_LE, 48000, 1, cycle, 0);
    assert(last(ETA_T_OPEN_OK, ETA_TAG_GENERATION));
    memset(&res, 0, sizeof res);
    double to = 2000, due = 3000, arrives = due, levels = 0;   /* us; to: when the DAC would run out */
    uint64_t sent = 0, next = 0, pos = 0;
    int nl = 0;
    bool begun = false; unsigned dry = 0, jumps = 0;
    uint16_t n = (uint16_t)(cycle * 48 / 1000);
    srand(5);
    for (double t = 0; t < 1.5e6; t += 20) {
        for (; arrives <= t; due += cycle, pos += n) {
            if (!(due >= at * 1e3 && due < (at + pause) * 1e3)) { sound(&pc, 5, pos, n, (uint64_t)(t * 1e3)); sent = pos + n; }
            arrives = due + cycle + (late ? rand() % late : 0);
        }
        const unsigned N = blk * 48 / 1000; static uint8_t o[96 * 4];
        for (int i = 0; i < 100; i++) {
            if (to - t > (double)blk * (most - 1)) break;
            memset(o, 0, sizeof o);
            if (!rx_take(o, N, (int64_t)((to > t ? to - t : 0) * 1e3))) break;
            for (int j = 0; j < (int)N; j++) {
                uint32_t x = eta_get32(o + 4 * j);
                if (x) { if (x != next + 1) jumps++; next = x - 1; begun = true; res.heard++; } else if (begun) res.silent++;
                if (begun) next++;
            }
            if (to < t) { dry += begun; to = t; }
            to += blk;
        }
        int was = ng;
        rx_tick((uint64_t)(t * 1e3), (int64_t)((to > t ? to - t : 0) * 1e3), dry);
        if (ng != was && t > 2e5) { levels += ((double)sent - (double)eta_get64(last(ETA_T_STATUS, ETA_TAG_PLAYED_POS))) / 48; nl++; }
    }
    res.gaps = r.c[C_GAPS]; res.late = r.c[C_LATE]; res.level = levels / nl;
    printf("%-6s block %4u  buffer %5u  sends %4u  late up to %4u  pause %2d: gaps %3u late %3u silent %5.2f ms dry %u jumps %u level %.2f ms\n", isfast?"fast":"normal", blk, buffer_us, cycle, late, pause, res.gaps, res.late, res.silent/48., dry, jumps, res.level);
}
int main(void) {
  for (int f = 0; f < 2; f++) { sim(f,2000,16,20000,500,0,0,0); sim(f,2000,16,20000,500,3000,0,0); sim(f,2000,16,20000,500,0,700,10); sim(f,2000,16,20000,500,0,700,25); sim(f,2000,16,10000,500,2000,0,0); sim(f,2000,16,10000,500,0,700,12); }
  unsigned b[] = {5000,3000,2000,1000};
  for (int i = 0; i < 4; i++) { sim(1,125,60,b[i],500,0,0,0); sim(1,125,60,b[i],250,400,0,0); sim(1,125,60,b[i],500,b[i]/4,0,0); sim(1,125,60,b[i],500,0,700,8); }
  sim(1,1000,16,5000,500,0,0,0); sim(1,1000,16,5000,500,1000,0,0); sim(1,1000,16,3000,500,0,0,0); sim(1,1000,16,3000,500,0,700,8);
}
