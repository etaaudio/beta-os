/* The USB DAC for the receiver, on FreeBSD: taken once, never stopped. The interface is Lyte OS's.   SPDX-License-Identifier: MIT */
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "usb.h"
#include "usb_error.h"
#include <sys/types.h>
#include <sys/sysctl.h>
#include "../eta-usb/usb_dac.h"

enum { MAX_OUT = 60 /* FreeBSD: 63 at most for one endpoint */, N_FB = 4, ALL = MAX_OUT + N_FB, MAX_PACKS = 80, SLOT = 80 * 1024 /* 10 ms of the largest packets */, FB_US = 8000 };
#define SILENT_NS 250000000ull

typedef struct {
    struct usbdevfs_urb *u;
    uint8_t *buf;
    void *at[MAX_PACKS];
    uint32_t len[MAX_PACKS], frames;
} piece;

bool usb_emulator;
static usb_dac d;
static piece x[ALL];
static int ctl = -1;
static uint8_t desc[16384];
static size_t ndesc;
static char name[128], why[96], lost_why[64];
static usb_stats n;
static bool dead = true, transfers, ran, stuck;
static unsigned running;   /* transfers in use: pieces, when it was started */
static unsigned head, queued, block = 2000 /* us of sound in a transfer */, pieces = 16;
static uint64_t began;   /* the oldest queued piece */

uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000 + (uint64_t)t.tv_nsec;
}

/* The emulator's device: USB Audio 1, 48 kHz, 16 bits, a packet every ms, no feedback. */
static bool emulated(void)
{
    static const dac_setting a = { .alt = 1, .ep_out = 1, .subslot = 2, .bits = 16, .ch = 2, .out_max = 192, .out_shift = 3 };
    d = (usb_dac){ .ac_if = 0, .as_if = 1, .set = { a }, .f = { { 2, 48000 } }, .nf = 1, .rate = 48000, .nominal = 48000 * 65536ull / 8000, .fb = 48000 * 65536ull / 8000 };
    return true;
}

#include "../usbtest/on_freebsd.h"

const usb_stats *usb_count(void) { return &n; }

unsigned usb_least(void)   /* the smallest block this DAC can have: one packet of its slowest setting */
{
    unsigned us = 125;
    for (unsigned i = 0; i < 3; i++) if (d.set[i].alt && 125u << d.set[i].out_shift > us) us = 125u << d.set[i].out_shift;
    return us;
}

void usb_block(unsigned us)
{
    block = us;
    pieces = (us >= 2000 ? 32000 : 16000) / us;   /* 15 to 32 ms of queue, but 7.5 ms with blocks of 0.125 ms */
    if (pieces > MAX_OUT) pieces = MAX_OUT;
}
const char *usb_name(void) { return name; }
const char *usb_why(void) { return why; }

unsigned usb_formats(usb_format *f, unsigned max)
{
    unsigned k = 0;
    for (; k < d.nf && k < max; k++) f[k] = (usb_format){ d.f[k].bytes, d.f[k].rate };
    return k;
}

static void stop(void) { if (transfers) finish(running); transfers = false; queued = head = 0; }

static void let_go(void)
{
    stop();
    if (io >= 0) close(io);
    if (ctl >= 0) close(ctl);
    io = ctl = -1;
    dead = true;
}

static bool lost(const char *step)   /* kept until a DAC plays again: "nothing on USB" alone hides what went wrong */
{
    int e = errno;
    let_go();
    snprintf(lost_why, sizeof lost_why, "%s (%d)", step, e);
    snprintf(why, sizeof why, "DAC lost: %s", lost_why);
    return false;
}

void usb_close(void) { if (ctl >= 0) lost(stuck ? "nothing came back" : "it stopped"); stuck = false; }

/* What FreeBSD last said went wrong on USB, such as TIMEOUT: a DAC that is plugged in but can't be read gets no file, and looks like none at all.
 * It may be from before: nothing says when a DAC that never worked is pulled out. Looked up once a second, as the search runs ten times. */
static const char *system_says(void)
{
    static char last[24];
    static uint64_t next;
    if (now_ns() < next) return last;
    next = now_ns() + 1000000000;
    size_t k = 0;
    if (sysctlbyname("kern.msgbuf", NULL, &k, NULL, 0)) return last;
    char *log = malloc(k + 1);
    if (log && !sysctlbyname("kern.msgbuf", log, &k, NULL, 0)) { log[k] = 0; usb_error(log, last, sizeof last); }
    free(log);
    return last;
}

bool usb_open(void)
{
    d.why = "nothing on USB";
    if (!find(usb_emulator, false)) {
        const char *e = strcmp(d.why, "nothing on USB") ? "" : system_says();   /* ETA shows the first 63 letters */
        snprintf(why, sizeof why, "no DAC: %s%s%s%s%s", d.why, *e ? ", last error " : "", e, *lost_why ? "; " : "", lost_why);
        let_go();
        return false;
    }
    for (char *p = name; *p; p++) if (*p < ' ' || *p > '~') *p = '?';   /* the device wrote it */
    for (int i = 0; i < ALL; i++) {
        if (!x[i].u) x[i].u = calloc(1, sizeof *x[i].u + MAX_PACKS * sizeof(struct usbdevfs_iso_packet_desc));
        if (!x[i].buf) x[i].buf = calloc(1, SLOT);
        if (!x[i].u || !x[i].buf) return lost("no memory");
        x[i].u->buffer = x[i].buf;
    }
    if (!usb_emulator && (!dac_stop(&d, ctl) || !dac_clock(&d, ctl, desc, ndesc) || (!d.nf && !dac_try_rates(&d, ctl)))) return lost(d.why);
    why[0] = 0;
    return true;
}

static bool send_fb(unsigned i) { dac_ask_feedback(&d, x[i].u, FB_US); return submit(i); }

bool usb_start(uint8_t bytes, uint32_t rate)
{
    stop();
    if (usb_emulator) {
        struct usbdevfs_setinterface off = { 1, 0 }, on = { 1, 1 };
        if (dac_ioctl(ctl, USBDEVFS_SETINTERFACE, &off) || dac_ioctl(ctl, USBDEVFS_SETINTERFACE, &on)) return lost("it won't start");
        d.a = &d.set[0];
        d.phase = 0;
    } else if (!dac_stop(&d, ctl) || !dac_set(&d, ctl, bytes, rate)) return lost(d.why);
    if (!(transfers = start_up())) return lost("no transfers");
    running = pieces;
    for (unsigned i = 0; i < running; i++) if (!open_ep(i, d.a->ep_out, block / 125 >> d.a->out_shift, d.a->out_max)) return lost("no room for sound");
    unsigned fb = FB_US / 125 >> d.a->fb_shift;
    for (unsigned i = MAX_OUT; i < ALL && d.a->ep_fb; i++)
        if (!open_ep(i, d.a->ep_fb, fb ? fb : 1, d.a->fb_max < 4 ? d.a->fb_max : 4) || !send_fb(i)) return lost("no feedback");
    n = (usb_stats){ 0 };
    dead = ran = false;
    return true;
}

int64_t usb_left_ns(void)
{
    int64_t left = queued ? (int64_t)(began + queued * (uint64_t)block * 1000) - (int64_t)now_ns() : 0;
    return left > 0 ? left : 0;
}

uint8_t *usb_piece(uint32_t *frames)
{
    if (dead || queued == running) return NULL;
    piece *p = &x[(head + queued) % running];
    *frames = p->frames = dac_packets(&d, p->u, block);
    return memset(p->buf, 0, (size_t)p->frames * d.a->subslot * 2);
}

bool usb_send(void)
{
    if (!submit((head + queued) % running)) return dead = true, false;
    dac_keep(&d);
    if (!queued) { began = now_ns(); n.dry += ran; }
    ran = true;
    queued++;
    return true;
}

bool usb_collect(void)
{
    for (int i; !dead && (i = finished()) != -1;) {
        if (i == -2) { dead = true; break; }
        if (i >= MAX_OUT) {
            n.feedback += dac_feedback(&d, x[i].u) == DAC_FB_OK;
            if (!send_fb((unsigned)i)) dead = true;
            continue;
        }
        n.bad += failed((unsigned)i);
        n.frames += x[i].frames;
        head = (head + 1) % running;   /* a DAC plays them in order */
        queued--;
        began = now_ns();              /* we look all the time: the next one has just begun */
        lost_why[0] = 0;
    }
    if (!dead && queued && now_ns() - began > SILENT_NS) { stuck = true; dead = true; }   /* the chip has forgotten us: take the DAC anew */
    return !dead;
}
