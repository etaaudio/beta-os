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
#include "../eta-usb/usb_dac.h"

enum { MAX_OUT = 16, N_FB = 4, ALL = MAX_OUT + N_FB, MAX_PACKS = 64, SLOT = MAX_PACKS * 1024, FB_US = 8000, PIECE_US = 2000 };
#define SILENT_NS 250000000ull
#define PIECE_NS (PIECE_US * 1000ll)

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
static unsigned head, queued;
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
const char *usb_name(void) { return name; }
const char *usb_why(void) { return why; }

unsigned usb_formats(usb_format *f, unsigned max)
{
    unsigned k = 0;
    for (; k < d.nf && k < max; k++) f[k] = (usb_format){ d.f[k].bytes, d.f[k].rate };
    return k;
}

static void stop(void) { if (transfers) finish(MAX_OUT); transfers = false; queued = head = 0; }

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

bool usb_open(void)
{
    d.why = "nothing on USB";
    if (!find(usb_emulator, false)) {
        snprintf(why, sizeof why, "no DAC: %s%s%s", d.why, *lost_why ? "; " : "", lost_why);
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
    for (unsigned i = 0; i < MAX_OUT; i++) if (!open_ep(i, d.a->ep_out, PIECE_US / 125 >> d.a->out_shift, d.a->out_max)) return lost("no room for sound");
    unsigned fb = FB_US / 125 >> d.a->fb_shift;
    for (unsigned i = MAX_OUT; i < ALL && d.a->ep_fb; i++)
        if (!open_ep(i, d.a->ep_fb, fb ? fb : 1, d.a->fb_max < 4 ? d.a->fb_max : 4) || !send_fb(i)) return lost("no feedback");
    n = (usb_stats){ 0 };
    dead = ran = false;
    return true;
}

int64_t usb_left_ns(void)
{
    int64_t left = queued ? (int64_t)(began + queued * PIECE_NS) - (int64_t)now_ns() : 0;
    return left > 0 ? left : 0;
}

uint8_t *usb_piece(uint32_t *frames)
{
    if (dead || queued == MAX_OUT) return NULL;
    piece *p = &x[(head + queued) % MAX_OUT];
    *frames = p->frames = dac_packets(&d, p->u, PIECE_US);
    return memset(p->buf, 0, (size_t)p->frames * d.a->subslot * 2);
}

bool usb_send(void)
{
    if (!submit((head + queued) % MAX_OUT)) return dead = true, false;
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
        head = (head + 1) % MAX_OUT;   /* a DAC plays them in order */
        queued--;
        began = now_ns();              /* we look all the time: the next one has just begun */
        lost_why[0] = 0;
    }
    if (!dead && queued && now_ns() - began > SILENT_NS) { stuck = true; dead = true; }   /* the chip has forgotten us: take the DAC anew */
    return !dead;
}
