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
#include <sys/ioctl.h>
#include <sys/sysctl.h>
#include <dev/usb/usb.h>
#include <dev/usb/usb_endian.h>
#include <dev/usb/usb_ioctl.h>
#include <dev/usb/usbdi.h>
static int io = -1;   /* the DAC again: requests go through one opening, transfers through another, as in FreeBSD's own library */
static struct usb_fs_endpoint ep[ALL];

/* FreeBSD counts interfaces and their settings in the order they are described; the DAC numbers them. */
static bool place(unsigned iface, unsigned alt, uint8_t *i_at, uint8_t *a_at)
{
    int seen = -1, last = -1, a = 0;
    for (size_t i = 0; i + 9 <= ndesc && desc[i] >= 2; i += desc[i]) {
        if (desc[i + 1] != 4 || desc[i] < 9) continue;
        if (desc[i + 2] != last) { seen++; a = 0; last = desc[i + 2]; } else a++;
        if (desc[i + 2] == iface && desc[i + 3] == alt) { *i_at = (uint8_t)seen; *a_at = (uint8_t)a; return true; }
    }
    return false;
}

/* usb_dac.c's ioctl. */
int dac_ioctl(int fd, unsigned long req, ...)
{
    va_list ap;
    va_start(ap, req);
    void *arg = va_arg(ap, void *);
    va_end(ap);
    if (req == USBDEVFS_CONTROL) {
        const struct usbdevfs_ctrltransfer *c = arg;
        struct usb_ctl_request r = { .ucr_data = c->data, .ucr_flags = USB_SHORT_XFER_OK };
        r.ucr_request.bmRequestType = c->bRequestType;
        r.ucr_request.bRequest = c->bRequest;
        USETW(r.ucr_request.wValue, c->wValue);
        USETW(r.ucr_request.wIndex, c->wIndex);
        USETW(r.ucr_request.wLength, c->wLength);
        return ioctl(fd, USB_DO_REQUEST, &r) ? -1 : r.ucr_actlen;
    }
    if (req == USBDEVFS_SETINTERFACE) {
        const struct usbdevfs_setinterface *s = arg;
        struct usb_alt_interface a;
        if (!place(s->interface, s->altsetting, &a.uai_interface_index, &a.uai_alt_index)) { errno = EINVAL; return -1; }
        if (!ioctl(fd, USB_SET_ALTINTERFACE, &a)) return 0;
        /* FreeBSD notes the setting before it asks the device, and won't ask again for one it has noted: by way of another one, then. */
        printf("the DAC refused setting %u once (%s): asked again\n", s->altsetting, strerror(errno));
        struct usb_alt_interface other = { a.uai_interface_index, a.uai_alt_index ? 0 : 1 };
        ioctl(fd, USB_SET_ALTINTERFACE, &other);
        usleep(100000);
        return ioctl(fd, USB_SET_ALTINTERFACE, &a);
    }
    errno = ENOTTY;
    return -1;
}

static bool find(bool emulator)
{
    glob_t g;
    bool ok = false;
    if (glob("/dev/ugen*.*", 0, NULL, &g)) return false;
    for (size_t i = 0; i < g.gl_pathc && !ok; i++) {
        struct usb_device_info info;
        int fd = open(g.gl_pathv[i], O_RDWR | O_CLOEXEC);
        if (fd < 0) continue;
        struct usb_gen_descriptor c = { .ugd_data = desc, .ugd_maxlen = sizeof desc };
        memset(desc, 0, sizeof desc);
        if (!ioctl(fd, USB_GET_DEVICEINFO, &info) && info.udi_class != UDCLASS_HUB && !ioctl(fd, USB_GET_FULL_DESC, &c)) {
            size_t whole = desc[2] | (size_t)desc[3] << 8;
            ndesc = whole < sizeof desc ? whole : sizeof desc;
            snprintf(name, sizeof name, "%s %s", info.udi_vendor, info.udi_product);
            ok = emulator ? strstr(name, "QEMU") && emulated() : info.udi_speed == USB_SPEED_HIGH && dac_parse(&d, desc, ndesc);
            printf("%s: %s, speed %d: %s\n", g.gl_pathv[i], name, info.udi_speed, ok ? "this one" : emulator ? "not it" : info.udi_speed != USB_SPEED_HIGH ? "not high speed" : d.why);
        }
        if (ok) {
            ctl = fd;
            io = open(g.gl_pathv[i], O_RDWR | O_CLOEXEC);
        } else close(fd);
    }
    globfree(&g);
    return ok && io >= 0;
}

static void open_ep(unsigned i, uint8_t no, unsigned packs, unsigned bytes)
{
    struct usb_fs_open o = { .max_bufsize = packs * bytes, .max_frames = packs, .ep_index = (uint8_t)i, .ep_no = no };
    if (ioctl(io, USB_FS_OPEN, &o)) die("FreeBSD won't open the DAC's endpoint");
    if (o.max_frames < packs || o.max_bufsize < packs * bytes) { printf("FAIL FreeBSD allows only %u packets, %u bytes\n", o.max_frames, o.max_bufsize); exit(1); }
}

static void submit(unsigned i)
{
    piece *p = &x[i];
    unsigned off = 0;
    for (int k = 0; k < p->u->number_of_packets; k++) {
        p->len[k] = p->u->iso_frame_desc[k].length;
        p->at[k] = p->buf + off;
        off += p->len[k];
    }
    ep[i] = (struct usb_fs_endpoint){ .ppBuffer = p->at, .pLength = p->len, .nFrames = (uint32_t)p->u->number_of_packets, .flags = USB_FS_FLAG_MULTI_SHORT_OK };
    struct usb_fs_start s = { .ep_index = (uint8_t)i };
    if (ioctl(io, USB_FS_START, &s)) die("FreeBSD won't take a transfer");
}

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

static void start_up(void)
{
    struct usb_fs_init init = { .pEndpoints = ep, .ep_index_max = ALL };
    if (ioctl(io, USB_FS_INIT, &init)) die("FreeBSD won't start transfers");
}

static int finished(void)   /* which piece came back, -1: none yet */
{
    struct usb_fs_complete c;
    if (ioctl(io, USB_FS_COMPLETE, &c)) {
        if (errno != EBUSY) die("the DAC is gone");
        return -1;
    }
    struct usbdevfs_urb *u = x[c.ep_index].u;
    for (int k = 0; c.ep_index >= MAX_OUT && k < u->number_of_packets; k++) {
        u->iso_frame_desc[k].actual_length = x[c.ep_index].len[k];
        u->iso_frame_desc[k].status = ep[c.ep_index].status != 0;
    }
    return c.ep_index;
}

static void rest(void) { poll(&(struct pollfd){ io, POLLIN | POLLOUT | POLLRDNORM | POLLWRNORM, 0 }, 1, 200); }
static bool failed(unsigned i) { return ep[i].status; }

static void finish(unsigned n)
{
    for (unsigned i = 0; i < ALL; i++) if (i < n || (i >= MAX_OUT && d.a->ep_fb)) ioctl(io, USB_FS_STOP, &(struct usb_fs_stop){ .ep_index = (uint8_t)i });
    ioctl(io, USB_FS_UNINIT, &(struct usb_fs_uninit){ 0 });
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
    if (!find(emulator)) { printf("FAIL no DAC found that this can drive\n"); return 1; }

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
    start_up();
    for (unsigned i = 0; i < n; i++) open_ep(i, d.a->ep_out, ms * 8 >> d.a->out_shift, d.a->out_max);
    for (unsigned i = MAX_OUT; i < ALL && d.a->ep_fb; i++) open_ep(i, d.a->ep_fb, FB_US / 125 >> d.a->fb_shift ? FB_US / 125 >> d.a->fb_shift : 1, d.a->fb_max < 4 ? d.a->fb_max : 4);

    uint64_t at = 0, done = 0, bad = 0, fbs = 0, odd = 0, sum = 0, first = 0, last = 0, longest = 0;
    #define NEXT(i) do { x[i].frames = dac_packets(&d, x[i].u, ms * 1000); dac_keep(&d); sound(&x[i], tone, at); at += x[i].frames; submit(i); } while (0)
    for (unsigned i = MAX_OUT; i < ALL && d.a->ep_fb; i++) { dac_ask_feedback(&d, x[i].u, FB_US); submit(i); }
    for (unsigned i = 0; i < n; i++) NEXT(i);
    counts was = interrupts();
    uint64_t began = now_ns(), end = began + seconds * 1000000000ull;
    for (uint64_t leave = began + 1000000000; now_ns() < end;) {
        if (away && now_ns() > leave && leave + 500000000 < end) { while (now_ns() < leave + away * 1000000ull) { } leave += 1000000000; }
        int got = finished();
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
            submit(i);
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
