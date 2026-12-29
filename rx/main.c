/* βETA OS's receiver: takes the DAC, keeps it running, and plays what an ETA sender sends. One loop on a core of its own that never sleeps.
 * ETA's rules are Lyte OS's eta.c, and so is the plan of this file.   SPDX-License-Identifier: MIT
 *
 *   receiver <network port> <name> <buffer, ms> [emulator]   0: the starter's figures come in, 3: signs of life go out */
#include "net.h"
#include "usb.h"
#include <sys/types.h>
#include <sys/procctl.h>
#include <sys/random.h>
#include <sys/sysctl.h>
#include <errno.h>
#include <grp.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include "update.h"

enum { RX_USER = 1000, NUMBERS_FD = 0, ALIVE_FD = 3 };
#define MS 1000000ull

static uint8_t dac_bytes;       /* the DAC's format now */
static uint32_t dac_rate;
static usb_stats was;           /* at the last check of how it plays */
static uint64_t from;

static void beat(char how)   /* once a second: 'd' the DAC plays as it should, 'n' it doesn't or there is none */
{
    char t[160];
    ssize_t n;
    if (write(ALIVE_FD, &how, 1) < 0 && errno != EAGAIN) _exit(2);
    if (poll(&(struct pollfd){ NUMBERS_FD, POLLIN, 0 }, 1, 0) == 1 && (n = read(NUMBERS_FD, t, sizeof t - 1)) > 0) {
        t[n] = 0;
        rx_numbers(t);
    }
}

static bool drop_rights(void)
{
    int on = PROC_NO_NEW_PRIVS_ENABLE;
    return !setgroups(0, NULL) && !setresgid(RX_USER, RX_USER, RX_USER) && !setresuid(RX_USER, RX_USER, RX_USER) &&
           !procctl(P_PID, 0, PROC_NO_NEW_PRIVS_CTL, &on) && setuid(0);
}

/* The same on every start, without storing it, and not showing the serial number it comes from. */
static void device_id(uint8_t id[ETA_DEVID_LEN])
{
    char b[128] = "beta-os:";
    size_t n = sizeof b - 9;
    n = sysctlbyname("hw.fdt.serial-number", b + 8, &n, NULL, 0) ? 8 : n + 8;
    for (int half = 0; half < 2; half++) {   /* FNV-1a, as ETA's own eta_host_id: an identifier, not a secret */
        uint64_t x = half ? 0x84222325cbf29ce4ull : 0xcbf29ce484222325ull;
        for (size_t i = 0; i < n; i++) x = (x ^ (uint8_t)b[i]) * 0x100000001b3ull;
        eta_put64(id + 8 * half, x);
    }
}

static unsigned block;   /* what USB runs with, us */

static bool dac_start(uint8_t bytes, uint32_t rate)
{
    block = rx_block();
    usb_block(block);
    if (!usb_start(bytes, rate)) return false;
    dac_bytes = bytes;
    dac_rate = rate;
    was = *usb_count();
    from = now_ns();
    printf("receiver: %s at %u Hz, %u bit, blocks of %u us\n", usb_name(), rate, bytes * 8, block);
    return true;
}

static void still_here(void) { rx_tick(now_ns(), 0, usb_count()->dry); }   /* STATUS: after 500 ms without, the sender gives up */

bool rx_output(eta_format f, uint32_t rate)
{
    uint8_t bytes = f == ETA_FMT_S16_LE ? 2 : f == ETA_FMT_S24_3LE ? 3 : 4;
    if (bytes == dac_bytes && rate == dac_rate) return true;
    usb_meanwhile = still_here;
    bool ok = dac_start(bytes, rate);
    usb_meanwhile = NULL;
    return ok;
}

static bool find_dac(void)   /* at the lowest rate and the largest sample size */
{
    static const uint8_t code[] = { [2] = ETA_FMT_S16_LE, [3] = ETA_FMT_S24_3LE, [4] = ETA_FMT_S32_LE };
    usb_format u[RX_FORMATS], best = { 0 };
    rx_format f[RX_FORMATS];
    if (!usb_open()) return false;
    unsigned n = usb_formats(u, RX_FORMATS);
    for (unsigned i = 0; i < n; i++) {
        f[i] = (rx_format){ code[u[i].bytes], u[i].rate };
        if (!i || u[i].rate < best.rate || (u[i].rate == best.rate && u[i].bytes > best.bytes)) best = u[i];
    }
    if (!n) return false;
    rx_blocks(usb_least());
    if (!dac_start(best.bytes, best.rate)) return false;
    rx_dac(usb_name(), f, n);
    return true;
}

bool rx_update_busy(uint64_t now) { return update_busy(now); }
const char *rx_other(void) { return update_other(); }
bool rx_update(const uint8_t id[ETA_DEVID_LEN], bool playing, const uint8_t *b, size_t n, uint64_t now, uint8_t is[2], uint32_t *place)
{
    update_answer a;
    if (!update_message(id, playing, b, n, now, &a)) return false;
    is[0] = a.state; is[1] = a.why; *place = a.place;
    return true;
}

static bool updates(void)   /* the starter gives us memory for one, if this card can be updated. Before anything else gets that number */
{
    void *m = mmap(NULL, sizeof(struct update_shared), PROT_READ | PROT_WRITE, MAP_SHARED, UPDATE_FD, 0);
    close(UPDATE_FD);
    if (m != MAP_FAILED) update_init(m);
    return m != MAP_FAILED;
}

/* Songs sent ahead (SPEC 10.4) may use all memory that is free, less what eta.c keeps for the system. */
static uint64_t pages(const char *what)
{
    unsigned v = 0;
    size_t n = sizeof v;
    return sysctlbyname(what, &v, &n, NULL, 0) ? 0 : (uint64_t)v * (unsigned)getpagesize();
}
static uint64_t room(void)   /* on a large Pi, FreeBSD starts to look for memory to give back before eta.c's 100 MB are reached */
{
    static uint64_t early;
    if (!early) early = pages("vm.stats.vm.v_free_target") + (8 << 20);
    uint64_t more = early > 100 << 20 ? early - (100 << 20) : 0, n = pages("vm.stats.vm.v_free_count");
    return n > more ? n - more : 0;
}
static void back(uint8_t *at, size_t n)   /* new addresses in their place: the memory is free at once, which madvise doesn't promise here */
{
    if (mmap(at, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0) == MAP_FAILED) _exit(3);
}
static void songs(void)
{
    size_t n = (size_t)pages("vm.stats.vm.v_page_count");
    void *m = n ? mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0) : MAP_FAILED;
    if (m == MAP_FAILED) { printf("receiver: FAIL no songs ahead: no addresses for them\n"); return; }
    rx_songs(m, n, room, back);
    printf("receiver: up to %u MB for songs sent ahead\n", (unsigned)(room() >> 20));
}

static unsigned turns;   /* of the loop: shows how long one takes, whatever the compiler or kernel */
static int said = -1;   /* what was said about the DAC last; -1: nothing yet */

static void check_dac(void)   /* once a second. Running dry is no fault of the DAC: small buffers do */
{
    uint64_t t = now_ns() - from;
    if (t < 1000 * MS) return;
    const usb_stats *c = usb_count();
    double fps = (double)(c->frames - was.frames) * 1e9 / (double)t;
    bool ok = fps > dac_rate * .97 && fps < dac_rate * 1.03 && c->bad == was.bad && (usb_emulator || c->feedback != was.feedback);
    if (ok != said) printf("receiver: DAC %s: %.0f samples a second, %u bad, %u dry, %u feedback\n", ok ? "good" : "NOT good",
                           fps, c->bad - was.bad, c->dry - was.dry, c->feedback - was.feedback);
    said = ok;
    static unsigned checks, before;
    if (++checks % 30 == 0 && checks <= 300) printf("receiver: round its loop %.0f times a second\n", (double)(turns - before) * 1e9 / (double)t);
    before = turns;
    was = *c;
    from += t;
    beat(ok ? 'd' : 'n');
}

int main(int argc, char **argv)
{
    static uint8_t b[ETA_MAX_PACKET];
    uint8_t id[ETA_DEVID_LEN];
    uint16_t epoch;
    uint32_t most = 0;
    if (argc < 4) return 2;
    setvbuf(stdout, NULL, _IOLBF, 0);
    bool can = updates();
    net_if = argv[1];
    usb_emulator = argc > 4;
    if (!net_open(&most)) { sleep(1); return 4; }   /* the starter tries again */
    device_id(id);
    if (!drop_rights()) { printf("receiver: FAIL could not give up its rights\n"); return 1; }
    if (getrandom(&epoch, sizeof epoch, GRND_NONBLOCK) != sizeof epoch) epoch = (uint16_t)(now_ns() / 1000);
    rx_init(argv[2], (unsigned)atoi(argv[3]), id, epoch, most);
    rx_fast((unsigned)atoi(argv[3]) * 1000);   /* this core never sleeps, so a sender may ask for 0.5 ms and up, and send every 0.125 ms */
    rx_most_block(10000);
    if (can) rx_system("beta-os " VERSION);
    rx_no_way_back(update_no_way_back());
    printf("receiver: name %s, buffer %s ms, user %u, network open\n", argv[2], argv[3], (unsigned)getuid());

    songs();
    bool dac = false;
    uint64_t look = 0, tell = now_ns() + 1000 * MS;
    for (;; turns++) {
        if (dac && !usb_collect()) {   /* look for it again; the senders stay paired */
            usb_close();
            printf("receiver: %s\n", usb_why());
            rx_dac(usb_why(), NULL, 0);
            dac = false;
            dac_rate = 0;
            said = -1;
            look = now_ns() + 500 * MS;
        }
        size_t n;
        rx_addr a;
        for (int k = 0; k < 64 && net_next(b, sizeof b, &n, &a); k++) rx_packet(b, n, &a, now_ns());   /* a flood must not hold up USB */
        uint64_t now = now_ns();
        if (!dac && now >= tell) { tell = now + 1000 * MS; beat('n'); }   /* before every search too: one can wait seconds for a DAC that doesn't answer */
        if (now >= look) {   /* ten times a second */
            look = now + 95 * MS;
            if (!net_cable()) rx_cable_out();
            if (!dac && !(dac = find_dac())) {
                static char why[96];
                if (strcmp(why, usb_why())) {   /* the PC shows it as the DAC's name */
                    snprintf(why, sizeof why, "%s", usb_why());
                    printf("receiver: %s\n", why);
                    rx_dac(why, NULL, 0);
                }
            }
        }
        if (dac && rx_block() != block && !dac_start(dac_bytes, dac_rate)) continue;   /* `eta rx usb`: a short break */
        uint8_t *p;
        uint32_t k;
        while (dac && (p = usb_piece(&k)) && rx_take(p, k, usb_left_ns()) && usb_send()) {}
        rx_tick(now_ns(), dac ? usb_left_ns() : 0, usb_count()->dry);   /* the time now: a group is kept together by it */
        if (dac) check_dac(); else net_wait(100);
    }
}
