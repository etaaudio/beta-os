/* Can this system play straight to a USB DAC, and what does it cost? FreeBSD, and Linux to compare. Finds a USB Audio 2 DAC, plays silence or a
 * soft tone at the DAC's own pace, and says how it went. As root.   SPDX-License-Identifier: MIT
 *
 *   usbplay [-r rate] [-b bytes a sample] [-m ms a piece] [-n pieces] [-s seconds] [-t] [-f Hz] [-w] [-e] [-p ms]
 *     -t: a soft tone, else silence   -f: its pitch, else 440   -w: never sleep   -e: the emulator's sound device, which gives no feedback   -p: do nothing for so long, once a second */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <math.h>
#include <poll.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include "../eta-usb/usb_dac.h"

enum { MAX_OUT = 16, N_FB = 4, ALL = MAX_OUT + N_FB, MAX_PACKS = 128, SLOT = MAX_PACKS * 1024, FB_US = 8000 };

typedef struct {
    struct usbdevfs_urb *u;      /* as usb_dac.c fills it in */
    uint8_t *buf;
    void *at[MAX_PACKS];         /* FreeBSD wants each packet's place and length */
    uint32_t len[MAX_PACKS], frames;
} piece;

static usb_dac d;
static piece x[ALL];
static int ctl = -1;   /* the DAC */
static uint8_t desc[16384];
static size_t ndesc;
static char name[128];

static uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000 + (uint64_t)t.tv_nsec;
}

static void die(const char *what) { printf("FAIL %s (%s)\n", what, strerror(errno)); exit(1); }

/* The emulator's device: USB Audio 1, 48 kHz, 16 bits, a packet every ms, no feedback. Only to try the transfers. */
static bool emulated(void)
{
    static const dac_setting a = { .alt = 1, .ep_out = 1, .subslot = 2, .bits = 16, .ch = 2, .out_max = 192, .out_shift = 3 };
    d = (usb_dac){ .ac_if = 0, .as_if = 1, .set = { a }, .rate = 48000, .nominal = 48000 * 65536ull / 8000, .fb = 48000 * 65536ull / 8000 };
    d.a = &d.set[0];
    return true;
}

typedef struct { unsigned long *n; char *names; size_t count, bytes; } counts;   /* interrupts by source */

#ifdef __linux__
#include "on_linux.h"
#else
#include "on_freebsd.h"
#include <sys/sysctl.h>
static counts interrupts(void)
{
    counts c = { 0 };
    size_t n = 0;
    if (sysctlbyname("hw.intrcnt", NULL, &n, NULL, 0) || sysctlbyname("hw.intrnames", NULL, &c.bytes, NULL, 0)) return c;
    c.n = malloc(n);
    c.names = calloc(1, c.bytes + 1);
    if (sysctlbyname("hw.intrcnt", c.n, &n, NULL, 0) || sysctlbyname("hw.intrnames", c.names, &c.bytes, NULL, 0)) return c;
    c.count = n / sizeof *c.n;
    return c;
}

static void take(int iface)   /* from FreeBSD's own sound driver, if it has it */
{
    uint8_t at, alt;
    if (!place((unsigned)iface, 0, &at, &alt)) die("the DAC's own list of interfaces is wrong");
    int k = at;
    if (ioctl(ctl, USB_IFACE_DRIVER_DETACH, &k)) die("can't take the DAC from FreeBSD's sound driver (not root?)");
}

#endif

static unsigned pitch = 440;

static void sound(piece *p, bool tone, uint64_t at)
{
    unsigned b = d.a->subslot;
    for (uint32_t i = 0; i < p->frames; i++) {
        double t = (double)(at + i), up = t < d.rate ? t / d.rate : 1;   /* -36 dB, and a second to get there */
        int32_t v = tone ? (int32_t)(sin(2 * M_PI * pitch * t / d.rate) * up * 0.016 * 2147483647) : 0;
        for (unsigned c = 0; c < 2; c++) for (unsigned k = 0; k < b; k++) p->buf[(i * 2 + c) * b + k] = (uint8_t)((uint32_t)v >> (8 * (4 - b + k)));
    }
}

static void compare(counts a, counts b, double s)
{
    double all = 0;
    const char *p = b.names;
    printf("interrupts a second:");
    for (size_t i = 0; i < b.count && i < a.count && p < b.names + b.bytes; i++, p += strlen(p) + 1) {
        double r = (double)(b.n[i] - a.n[i]) / s;
        all += r;
        if (r >= .5) { int l = (int)strlen(p); while (l && p[l - 1] == ' ') l--; printf(" %.*s %.0f,", l, p, r); }
    }
    printf(" total %.0f\n", all);
}

int main(int argc, char **argv)
{
    unsigned rate = 44100, bytes = 0, ms = 4, n = 4, seconds = 10, away = 0;
    bool tone = false, awake = false, emulator = false;
    for (int o; (o = getopt(argc, argv, "r:b:m:n:s:p:f:twe")) != -1;)
        switch (o) {
        case 'r': rate = (unsigned)atoi(optarg); break;
        case 'b': bytes = (unsigned)atoi(optarg); break;
        case 'm': ms = (unsigned)atoi(optarg); break;
        case 'n': n = (unsigned)atoi(optarg); break;
        case 's': seconds = (unsigned)atoi(optarg); break;
        case 'p': away = (unsigned)atoi(optarg); break;
        case 'f': pitch = (unsigned)atoi(optarg); break;
        case 't': tone = true; break;
        case 'w': awake = true; break;
        case 'e': emulator = true; break;
        default: return 2;
        }
    if (ms < 1 || ms > MAX_PACKS / 8 || n < 2 || n > MAX_OUT || seconds < 1 || bytes > 4) { printf("FAIL: 1 to %d ms, 2 to %d pieces\n", MAX_PACKS / 8, MAX_OUT); return 2; }
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (!find(emulator, true)) { printf("FAIL no DAC found that this can drive\n"); return 1; }

    int ifs[2] = { d.ac_if, d.as_if };
    for (int i = 0; i < 2; i++) take(ifs[i]);
    if (!emulator) {
        if (!dac_stop(&d, ctl)) die(d.why);
        if (!dac_clock(&d, ctl, desc, ndesc)) die(d.why);
        if (!d.nf && !dac_try_rates(&d, ctl)) die(d.why);
        printf("it plays:");
        for (unsigned i = 0; i < d.nf; i++) printf(" %u/%d", d.f[i].rate, d.f[i].bytes * 8);
        printf("\n");
        for (unsigned i = 0, any = !bytes; any && i < d.nf; i++) if (d.f[i].rate == rate && d.f[i].bytes > bytes) bytes = d.f[i].bytes;   /* the largest */
        if (!dac_set(&d, ctl, (uint8_t)bytes, rate)) die(d.why);
        if (dac_rate(&d, ctl) != rate) die("its clock says another rate");
    } else {
        struct usbdevfs_setinterface off = { 1, 0 }, on = { 1, 1 };
        if (dac_ioctl(ctl, USBDEVFS_SETINTERFACE, &off) || dac_ioctl(ctl, USBDEVFS_SETINTERFACE, &on)) die("the emulator's device won't start");
    }
    rate = d.rate;

    for (int i = 0; i < ALL; i++) {
        x[i].u = calloc(1, sizeof *x[i].u + MAX_PACKS * sizeof(struct usbdevfs_iso_packet_desc));
        x[i].buf = calloc(1, SLOT);
        if (!x[i].u || !x[i].buf) die("no memory");
        x[i].u->buffer = x[i].buf;
    }
    if (!start_up()) die("no transfers");
    for (unsigned i = 0; i < n; i++) if (!open_ep(i, d.a->ep_out, ms * 8 >> d.a->out_shift, d.a->out_max)) die("the DAC's endpoint won't open");
    for (unsigned i = MAX_OUT; i < ALL && d.a->ep_fb; i++) if (!open_ep(i, d.a->ep_fb, FB_US / 125 >> d.a->fb_shift ? FB_US / 125 >> d.a->fb_shift : 1, d.a->fb_max < 4 ? d.a->fb_max : 4)) die("the feedback endpoint won't open");

    uint64_t at = 0, done = 0, bad = 0, fbs = 0, odd = 0, sum = 0, first = 0, last = 0, longest = 0;
    #define NEXT(i) do { x[i].frames = dac_packets(&d, x[i].u, ms * 1000); dac_keep(&d); sound(&x[i], tone, at); at += x[i].frames; if (!submit(i)) die("a transfer was refused"); } while (0)
    for (unsigned i = MAX_OUT; i < ALL && d.a->ep_fb; i++) { dac_ask_feedback(&d, x[i].u, FB_US); if (!submit(i)) die("a transfer was refused"); }
    for (unsigned i = 0; i < n; i++) NEXT(i);
    counts was = interrupts();
    uint64_t began = now_ns(), end = began + seconds * 1000000000ull;
    for (uint64_t leave = began + 1000000000; now_ns() < end;) {
        if (away && now_ns() > leave && leave + 500000000 < end) { while (now_ns() < leave + away * 1000000ull) { } leave += 1000000000; }
        int got = finished();
        if (got == -2) die("the DAC is gone");
        if (got < 0) {
            if (now_ns() - (last ? last : began) > 1000000000) die("nothing came back for a second");
            if (!awake) rest();
            continue;
        }
        unsigned i = (unsigned)got;
        uint64_t now = now_ns();
        if (i >= MAX_OUT) {
            struct usbdevfs_urb *u = x[i].u;
            if (failed(i)) bad++;
            dac_fb f = dac_feedback(&d, u);
            if (f == DAC_FB_OK) { fbs++; sum += d.fb; }
            odd += f == DAC_FB_ODD;
            dac_ask_feedback(&d, u, FB_US);
            if (!submit(i)) die("a transfer was refused");
            continue;
        }
        if (failed(i)) bad++;
        if (last && now - last > longest) longest = now - last;
        if (!first) first = now; else done++;
        last = now;
        NEXT(i);
    }
    double s = (double)(now_ns() - began) / 1e9;
    counts is = interrupts();
    double lost = (double)(last - first) / 1e6 - (double)done * ms;   /* pieces last exactly `ms`: more time than that is a hole. Less: the first came back late */
    printf("%s at %u Hz, %u bit, %s, %u pieces of %u ms, %s, %u s\n", name, rate, d.a->subslot * 8u, tone ? "tone" : "silence", n, ms, awake ? "never sleeping" : "sleeping", seconds);
    printf("pieces %llu, failed %llu, time lost %.1f ms, longest wait %.2f ms\n", (unsigned long long)done, (unsigned long long)bad, lost, (double)longest / 1e6);
    if (d.a->ep_fb) printf("feedback %llu times, %.3f Hz on average, odd %llu\n", (unsigned long long)fbs, fbs ? (double)sum / (double)fbs * 8000 / 65536 : 0., (unsigned long long)odd);
    compare(was, is, s);
    bool ok = !bad && done && lost < 2 && (fbs || !d.a->ep_fb);
    printf("%s\n\n", ok ? "OK" : "NOT CLEAN");
    finish(n);
    if (!emulator) dac_stop(&d, ctl);
    return !ok;
}
