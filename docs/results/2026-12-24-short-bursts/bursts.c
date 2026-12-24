/* βETA's real rx/eta.c, driven as rx/main.c drives it, by a pretend DAC with its own clock: 2 ms pieces, queue of 16, 192 kHz/24 bit, 20 ms buffer.
 * A sender opens, sends a counting signal, closes, waits. Every frame handed to the DAC is recorded and compared. */
#include "eta.c"
#include <assert.h>
#include <stdlib.h>
enum { R = 192000, B = 6, PIECE = 2000 };
static uint64_t T = 1000000000; static double ppm;
static uint32_t *rec; static uint64_t nrec, starts; static uint64_t doneat[16]; static int q; static unsigned dry; static bool ran;
static bool okgot; static uint64_t played; static bool running;
void rx_send(const rx_addr *to, const uint8_t *b, size_t n) {
    eta_ctrl_hdr h; eta_tlv_index t; (void)to;
    if (eta_ctrl_hdr_read(b, n, &h) || eta_tlv_index_build(b, n, &t) < 0) return;
    if (h.type == ETA_T_OPEN_OK) okgot = true;
    if (h.type == ETA_T_ERROR) printf("ERROR from the receiver\n");
    if (h.type == ETA_T_STATUS) { running = t.v[ETA_TAG_OUTPUT_RUNNING] && *t.v[ETA_TAG_OUTPUT_RUNNING]; if (t.v[ETA_TAG_PLAYED_POS]) played = eta_get64(t.v[ETA_TAG_PLAYED_POS]); }
}
static bool same_fmt;
bool rx_output(eta_format f, uint32_t rate) { assert(f == ETA_FMT_S24_3LE && rate == R); if (!same_fmt) starts++; same_fmt = true; return true; }
static int64_t left(void) { return q && doneat[q - 1] > T ? (int64_t)(doneat[q - 1] - T) : 0; }
static void turn(void) {   /* one round of main()'s loop */
    static uint8_t o[4096 * B];
    while (q && doneat[0] <= T) memmove(doneat, doneat + 1, (size_t)--q * sizeof *doneat);
    while (q < 16) {
        uint32_t k = R / 1000 * PIECE / 1000; memset(o, 0, k * B);
        if (!rx_take(o, k, left())) break;
        for (uint32_t i = 0; i < k; i++) rec[nrec++] = o[i * B] | o[i * B + 1] << 8 | (uint32_t)o[i * B + 2] << 16;
        if (!q) dry += ran; ran = true;
        uint64_t from = q ? doneat[q - 1] : T; doneat[q++] = from + (uint64_t)(PIECE * 1000 * (1 + ppm * 1e-6));
    }
    rx_tick(T, left(), dry); T += 20000;
}
static const rx_addr me = { .ip = { 1 }, .port = 5 };
static uint8_t m[1500];
static void ctl(uint8_t type, uint16_t gen) {
    uint8_t v[4]; eta_ctrl_begin(m, sizeof m, type, 7);
#define TL(t, n) eta_ctrl_add_tlv(m, sizeof m, t, v, n)
    if (type == ETA_T_HELLO) { v[0] = ETA_VERSION; TL(ETA_TAG_VERSIONS, 1); }
    else { eta_put16(v, gen); TL(ETA_TAG_GENERATION, 2); }
    if (type == ETA_T_OPEN) { v[0] = ETA_FMT_S24_3LE; TL(ETA_TAG_FORMAT, 1); eta_put32(v, R); TL(ETA_TAG_RATE, 4); eta_put16(v, 1472); TL(ETA_TAG_MAX_PACKET, 2);
        v[0] = eta_packets_per_cycle(R, B, 1472 - ETA_AUDIO_HDR, CYC); TL(ETA_TAG_PACKETS_PER_CYCLE, 1); eta_put16(v, CYC); TL(ETA_TAG_CYCLE_US, 2); }
    rx_packet(m, (size_t)eta_ctrl_finish(m), &me, T);
}
static void run(uint64_t ns) { for (uint64_t e = T + ns; T < e;) turn(); }
int main(void) {
    static const uint8_t id[ETA_DEVID_LEN] = { 1 }; static uint8_t pay[1500]; rx_format f = { ETA_FMT_S24_3LE, R }; ppm = PPM; srand(1);
    rec = calloc(R * 200u, 4); rx_init("t", 20, id, 1, 1500); rx_fast(20000); rx_blocks(125); rx_dac("d", &f, 1); ctl(ETA_T_HELLO, 0);
    struct { double play, gap; } round[] = { { 2, 1 }, { 1, .3 }, { .6, .1 } };
    uint16_t gen = 0; uint32_t v = 1; int bad = 0;
    for (int g = 0; g < 3; g++) { run(4000000000ull); for (int b = 0; b < 5; b++) {
        ctl(ETA_T_OPEN, ++gen); assert(okgot); okgot = false; uint64_t t0 = T, at = nrec; uint32_t first = v, frames = (uint32_t)(round[g].play * R), sent = 0; uint32_t seq = 0; uint64_t cy = 0, worst = 0;
        while (sent < frames) {
            uint64_t due = t0 + ++cy * CYC * 1000ull + (uint64_t)(rand() % JIT) * 1000; while (T < due) turn();
            uint32_t want = (uint32_t)((uint64_t)R * CYC * cy / 1000000); if (want > frames) want = frames;
            while (sent < want) { uint32_t k = want - sent; if (k > (1472 - ETA_AUDIO_HDR) / B) k = (1472 - ETA_AUDIO_HDR) / B;
                eta_audio_hdr h = { gen, (uint16_t)k, seq++, 0, sent }; eta_audio_hdr_write(m, &h);
                for (uint32_t i = 0; i < k; i++, v++) for (int c = 0; c < 2; c++) for (int y = 0; y < 3; y++) m[ETA_AUDIO_HDR + i * B + c * 3 + y] = (uint8_t)(v >> 8 * y);
                rx_packet(m, ETA_AUDIO_HDR + k * B, &me, T); sent += k; }
        }
        (void)pay; uint64_t tc = T; ctl(ETA_T_CLOSE, gen); uint32_t gaps = r.c[C_GAPS]; run((uint64_t)(round[g].gap * 1e9)); (void)tc;
        uint32_t got = 0, exp = first; uint64_t lead = 0; bool order = true;
        for (uint64_t i = at; i < nrec; i++) { if (!rec[i]) { if (!got) lead++; continue; } if (rec[i] < first) continue; if (rec[i] != exp) order = false; exp = rec[i] + 1; got++; }
        bool ok = got == frames && order && rec[at + lead] == first; bad += !ok; (void)worst;
        printf("round %d burst %d: sent %6u, reached the DAC %6u, %s, first sound after %4.1f ms, gaps %u, last STATUS %.0f ms\n", g + 1, b + 1, frames, got, ok ? "all, in order" : "NOT THE SAME", lead * 1e3 / R + 0.0, gaps, played * 1e3 / R);
    } }
    printf("cycle %d us, up to %d us late, DAC %+d ppm: %d of 15 bursts wrong; DAC set %llu time(s), dry %u\n", CYC, JIT, PPM, bad, (unsigned long long)starts, dry); return !!bad;
}
