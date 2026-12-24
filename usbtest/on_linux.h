/* What usbplay.c needs from the system, on Linux: to compare Lyte OS with FreeBSD by the same program. SPDX-License-Identifier: MIT */
#include <sys/ioctl.h>
#define dac_ioctl ioctl   /* usb_dac.c speaks Linux already */

static bool find(bool emulator, bool tell)
{
    (void)tell;
    glob_t g;
    if (glob("/dev/bus/usb/*/*", 0, NULL, &g)) return false;
    for (size_t i = 0; i < g.gl_pathc && ctl < 0; i++) {
        int fd = open(g.gl_pathv[i], O_RDWR | O_CLOEXEC);
        ssize_t n = fd < 0 ? -1 : read(fd, desc, sizeof desc);   /* 18 bytes about the device, then its settings */
        if (n > 18) {
            bool qemu = desc[8] == 0xf4 && desc[9] == 0x46 && desc[10] == 2 && !desc[11];
            int speed = ioctl(fd, USBDEVFS_GET_SPEED, NULL);
            snprintf(name, sizeof name, "USB device %02x%02x:%02x%02x", desc[9], desc[8], desc[11], desc[10]);
            ndesc = (size_t)n - 18;
            memmove(desc, desc + 18, ndesc);
            if (emulator ? qemu && emulated() : speed == 3 && dac_parse(&d, desc, ndesc)) { ctl = fd; printf("%s: %s, speed %d: this one\n", g.gl_pathv[i], name, speed); }
        }
        if (fd >= 0 && fd != ctl) close(fd);
    }
    globfree(&g);
    return ctl >= 0;
}

static void take(int iface)
{
    struct usbdevfs_disconnect_claim c = { .interface = (unsigned)iface };
    if (ioctl(ctl, USBDEVFS_DISCONNECT_CLAIM, &c)) die("can't take the DAC (not root?)");
}

static bool start_up(void) { return true; }
static bool open_ep(unsigned i, uint8_t no, unsigned packs, unsigned bytes) { (void)i; (void)no; (void)packs; (void)bytes; return true; }

static bool submit(unsigned i)
{
    x[i].u->usercontext = &x[i];
    return !ioctl(ctl, USBDEVFS_SUBMITURB, x[i].u);
}

static int finished(void)   /* which piece came back, -1: none yet, -2: the DAC is gone */
{
    struct usbdevfs_urb *u;
    if (!ioctl(ctl, USBDEVFS_REAPURBNDELAY, &u)) return (int)((piece *)u->usercontext - x);
    return errno == EAGAIN ? -1 : -2;
}

static void rest(void) { poll(&(struct pollfd){ ctl, POLLOUT, 0 }, 1, 200); }

static bool failed(unsigned i)
{
    bool bad = x[i].u->status;
    for (int k = 0; k < x[i].u->number_of_packets; k++) bad |= x[i].u->iso_frame_desc[k].status != 0;
    return bad;
}

static void finish(unsigned n)
{
    for (unsigned i = 0; i < ALL; i++) if (i < n || (i >= MAX_OUT && d.a->ep_fb)) ioctl(ctl, USBDEVFS_DISCARDURB, x[i].u);
}

/* "name\0name\0" and a number for each, as FreeBSD has it: every line of /proc/interrupts, all cores together. */
static counts interrupts(void)
{
    counts c = { calloc(256, sizeof *c.n), calloc(256, 64), 0, 0 };
    char b[1024];
    FILE *f = fopen("/proc/interrupts", "r");
    for (bool first = true; f && fgets(b, sizeof b, f) && c.count < 256; first = false) {
        char *p = strchr(b, ':'), *e;
        if (first || !p) continue;
        for (p++;; p = e) { unsigned long v = strtoul(p, &e, 10); if (e == p) break; c.n[c.count] += v; }
        p += strspn(p, " \t");
        p[strcspn(p, "\n")] = 0;
        c.bytes += (size_t)snprintf(c.names + c.bytes, 64, "%.60s", p) + 1;
        c.count++;
    }
    if (f) fclose(f);
    return c;
}
