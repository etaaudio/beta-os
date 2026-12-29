/* Sound to a USB DAC through FreeBSD's ugen: the transfers, and usb_dac.c's ioctl. For usbplay.c and rx/usb.c, which define `piece`, x, d, ctl,
 * desc, ndesc, name and emulated() first. No full rights needed for a DAC that is handed over.   SPDX-License-Identifier: MIT */
#include <sys/ioctl.h>
#include <dev/usb/usb.h>
#include <dev/usb/usb_endian.h>
#include <dev/usb/usb_ioctl.h>
#include <dev/usb/usbdi.h>
static int io = -1;   /* the DAC again: requests go through one opening, transfers through another, as in FreeBSD's own library */
static struct usb_fs_endpoint ep[ALL];
void (*usb_meanwhile)(void);   /* called between the steps of a start or stop, each of which can take a while; NULL: nothing */
static void meanwhile(void) { int e = errno; if (usb_meanwhile) usb_meanwhile(); errno = e; }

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

/* FreeBSD says "input/output error" to everything, and waits 5 s for an answer. usb_dac.c wants to know what is gone and what is late. */
static int why_not(time_t since)
{
    if (errno == ENXIO) errno = ENODEV;
    else if (errno == EIO && time(NULL) - since >= 4) errno = ETIMEDOUT;
    return -1;
}

/* usb_dac.c's ioctl. */
int dac_ioctl(int fd, unsigned long req, ...)
{
    va_list ap;
    va_start(ap, req);
    void *arg = va_arg(ap, void *);
    va_end(ap);
    meanwhile();
    if (req == USBDEVFS_CONTROL) {
        const struct usbdevfs_ctrltransfer *c = arg;
        struct usb_ctl_request r = { .ucr_data = c->data, .ucr_flags = USB_SHORT_XFER_OK };
        r.ucr_request.bmRequestType = c->bRequestType;
        r.ucr_request.bRequest = c->bRequest;
        USETW(r.ucr_request.wValue, c->wValue);
        USETW(r.ucr_request.wIndex, c->wIndex);
        USETW(r.ucr_request.wLength, c->wLength);
        time_t t = time(NULL);
        return ioctl(fd, USB_DO_REQUEST, &r) ? why_not(t) : r.ucr_actlen;
    }
    if (req == USBDEVFS_SETINTERFACE) {
        const struct usbdevfs_setinterface *s = arg;
        struct usb_alt_interface a;
        if (!place(s->interface, s->altsetting, &a.uai_interface_index, &a.uai_alt_index)) { errno = EINVAL; return -1; }
        time_t t = time(NULL);
        if (!ioctl(fd, USB_SET_ALTINTERFACE, &a)) return 0;
        if (why_not(t), errno == ENODEV || errno == ETIMEDOUT) return -1;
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

static bool find(bool emulator, bool tell)   /* tell: what is on USB */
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
            if (emulator) ok = strstr(name, "QEMU") && emulated();
            else if (info.udi_speed == USB_SPEED_HIGH) ok = dac_parse(&d, desc, ndesc);
            else d.why = "not high speed";   /* many USB isolators only let 12 Mbit/s through */
            if (tell) printf("%s: %s, speed %d: %s\n", g.gl_pathv[i], name, info.udi_speed, ok ? "this one" : emulator ? "not it" : d.why);
        }
        if (ok) {
            ctl = fd;
            io = open(g.gl_pathv[i], O_RDWR | O_CLOEXEC);
        } else close(fd);
    }
    globfree(&g);
    return ok && io >= 0;
}

static bool open_ep(unsigned i, uint8_t no, unsigned packs, unsigned bytes)
{
    struct usb_fs_open o = { .max_bufsize = packs * bytes, .max_frames = packs, .ep_index = (uint8_t)i, .ep_no = no };
    return !ioctl(io, USB_FS_OPEN, &o) && o.max_frames >= packs && o.max_bufsize >= packs * bytes;
}

static bool submit(unsigned i)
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
    return !ioctl(io, USB_FS_START, &s);
}

static bool start_up(void)
{
    struct usb_fs_init init = { .pEndpoints = ep, .ep_index_max = ALL };
    return !ioctl(io, USB_FS_INIT, &init);
}

static int finished(void)   /* which piece came back, -1: none yet, -2: the DAC is gone */
{
    struct usb_fs_complete c;
    if (ioctl(io, USB_FS_COMPLETE, &c)) return errno == EBUSY ? -1 : -2;
    struct usbdevfs_urb *u = x[c.ep_index].u;
    for (int k = 0; c.ep_index >= MAX_OUT && k < u->number_of_packets; k++) {
        u->iso_frame_desc[k].actual_length = x[c.ep_index].len[k];
        u->iso_frame_desc[k].status = ep[c.ep_index].status != 0;
    }
    return c.ep_index;
}

__attribute__((unused)) static void rest(void) { poll(&(struct pollfd){ io, POLLIN | POLLOUT | POLLRDNORM | POLLWRNORM, 0 }, 1, 200); }
static bool failed(unsigned i)   /* a lost packet counts as sent, with 0 bytes: FreeBSD's status alone doesn't tell */
{
    for (int k = 0; k < x[i].u->number_of_packets; k++) if (x[i].len[k] < x[i].u->iso_frame_desc[k].length) return true;
    return ep[i].status;
}

static void finish(unsigned n)
{
    for (unsigned i = 0; i < ALL; i++) if (i < n || (i >= MAX_OUT && d.a && d.a->ep_fb)) ioctl(io, USB_FS_STOP, &(struct usb_fs_stop){ .ep_index = (uint8_t)i });
    /* one by one: FreeBSD waits 2 of its clock's ticks for each, 20 ms on our kernels, and all at once would be 0.4 s without a word */
    for (unsigned i = 0; i < ALL; i++) if (!ioctl(io, USB_FS_CLOSE, &(struct usb_fs_close){ .ep_index = (uint8_t)i })) meanwhile();
    ioctl(io, USB_FS_UNINIT, &(struct usb_fs_uninit){ 0 });
}
