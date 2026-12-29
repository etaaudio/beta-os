/* βETA OS's first program on the music card: brings the network port up, hands the DAC to the receiver, keeps that running, counts, and
 * restarts the Pi if USB has died. Also runs under standard FreeBSD, as the card's fallback.   SPDX-License-Identifier: MIT */
#include "first.h"
#include "card.h"
#include "once.h"
#include "place.h"
#include "update.h"
#include <sys/disk.h>
#include "other.h"
#include <sys/gpio.h>
#include <sys/ioctl.h>
#include <sys/rtprio.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/watchdog.h>
#include <dev/usb/usb.h>
#include <dev/usb/usb_ioctl.h>
#include <errno.h>
#include <glob.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet6/in6_var.h>
#include <netinet6/nd6.h>
#include <signal.h>

enum { RX_USER = 1000, HANG_S = 12 /* FreeBSD waits 5 s for a DAC that just went, and we may ask twice */, USB_GONE_S = 9, COUNT_S = 10 };

static bool small;   /* our kernel, not standard FreeBSD */
static char port[IFNAMSIZ];
static struct { char name[33]; int buffer_ms, sound_core, busy, log, ode, other; } opt = { "Beta-OS", 20, 1, 0, 0, 0, 0 };

static int lamp = -1;   /* the Pi's pins, once the green light's is ours */
static int red = -1, red_pin;   /* the same for the red light */
static bool ok = true;   /* every check at the start went well */

static void failed(const char *what) { ok = false; say("FAIL %s\n", what); }

/* Through the pins, not FreeBSD's gpioled: that one would turn the red light off for good. The Pi 4's green light is pin 42, lit when high, and the
 * Pi's other chip with pins has only 8, so it refuses. No light: the music goes on without */
enum { GREEN = 42 };
static void find_light(const char *model)
{
    struct gpio_pin p = { .gp_pin = GREEN, .gp_flags = GPIO_PIN_OUTPUT };
    for (int i = 0; i < 4 && lamp < 0 && strstr(model, "Raspberry Pi 4"); i++) {
        char dev[16];
        snprintf(dev, sizeof dev, "/dev/gpioc%d", i);
        lamp = open(dev, O_RDWR | O_CLOEXEC);
        if (lamp >= 0 && ioctl(lamp, GPIOSETCONFIG, &p)) { close(lamp); lamp = -1; }
    }
    say("green light: %s\n", lamp >= 0 ? "found" : "none");
}

/* The red light is on that other chip, beside the SD card's voltage: only a pin with exactly this name will do. High is off, as the name says */
static void find_red(const char *model)
{
    for (int i = 0; i < 4 && red < 0 && strstr(model, "Raspberry Pi 4"); i++) {
        char dev[16];
        snprintf(dev, sizeof dev, "/dev/gpioc%d", i);
        int f = open(dev, O_RDWR | O_CLOEXEC);
        struct gpio_pin p = { 0 };
        for (; f >= 0 && red < 0 && p.gp_pin < 8 && !ioctl(f, GPIOGETCONFIG, &p); p.gp_pin++)
            if (!strcmp(p.gp_name, "PWR_LED_OFF")) { red = f; red_pin = p.gp_pin; }
        if (f >= 0 && red < 0) close(f);
    }
    say("red light: %s\n", red >= 0 ? "found" : "none");
}

static void light(bool steady)   /* each pass of the main loop: steady is written once, anything else blinks */
{
    static bool on;
    static int was = -1, told = -1;
    if (told != steady) {
        say("%.1f s: green light: %s\n", now(), steady ? "steady" : "blinking");
        struct gpio_req off = { red_pin, steady };   /* the red light is on only while something isn't right */
        if (red >= 0 && ioctl(red, GPIOSET, &off)) say("the red light refused: %s\n", strerror(errno));
    }
    told = steady;
    on = steady || !on;
    struct gpio_req r = { GREEN, on };
    if (on != was && lamp >= 0) ioctl(lamp, GPIOSET, &r);
    was = on;
}

static void read_options(const char *path)   /* one "name=value" a line; # starts a remark */
{
    char l[128];
    FILE *f = fopen(path, "r");
    while (f && fgets(l, sizeof l, f)) {
        int v;
        l[strcspn(l, "#\r\n \t")] = 0;
        if (!*l) continue;
        if (!strncmp(l, "name=", 5) && l[5] && strlen(l + 5) < sizeof opt.name && strspn(l + 5, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-") == strlen(l + 5)) strcpy(opt.name, l + 5);
        else if (sscanf(l, "buffer_ms=%d", &v) == 1 && v >= 1 && v <= 500) opt.buffer_ms = v;
        else if (sscanf(l, "sound_core=%d", &v) == 1 && v >= -1 && v <= 3) { opt.sound_core = v; opt.ode = 0; }   /* -1: whichever is free */
        else if (sscanf(l, "busy=%d", &v) == 1) opt.busy = v != 0;   /* no other core ever sleeps either */
        else if (sscanf(l, "log=%d", &v) == 1) opt.log = v != 0;     /* every count onto the card */
        else if (sscanf(l, "other_after=%d", &v) == 1 && v >= 0) opt.other = v;   /* a test: so many seconds after the start, the other system, once */
        else if (!strcmp(l, "layout=ode") && num("hw.ncpu") >= 4) { opt.ode = 1; opt.sound_core = 3; }   /* core 0 USB, 1 programs, 2 network, 3 sound */
        else if (!strcmp(l, "layout=beta")) { opt.ode = 0; opt.sound_core = 1; }
        else if (!strcmp(l, "emulator=1")) emulator = true;   /* only for our own tests: QEMU's sound device is a DAC */
        else say("BETA.TXT: \"%.40s\" not understood, left out\n", l);
    }
    if (f) fclose(f);
}

static int net_on_core(int core)   /* the network port's interrupts, found by name; the emulator's port is a "virtio_pci" */
{
    size_t k = 0;
    int moved = 0;
    cpuset_t s; CPU_ZERO(&s); CPU_SET(core, &s);
    if (sysctlbyname("hw.intrnames", NULL, &k, NULL, 0)) return 0;
    char *names = calloc(1, k + 1);
    if (names && !sysctlbyname("hw.intrnames", names, &k, NULL, 0)) for (char *p = names; p < names + k; p += strlen(p) + 1) {
        int line;
        if (sscanf(p, "gic0,s%d:", &line) == 1 && (strstr(p, "genet") || strstr(p, "rtio_pci"))) moved += !cpuset_setaffinity(CPU_LEVEL_WHICH, CPU_WHICH_IRQ, line + 32, sizeof s, &s);
    }
    free(names);
    return moved;
}

static int kernel_off(int first)   /* the kernel's own threads stay below this core, except those that belong to one */
{
    int who[] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL }, moved = 0;
    size_t n = 0;
    cpuset_t s, now_; CPU_ZERO(&s);
    for (int c = 0; c < first; c++) CPU_SET(c, &s);
    sysctl(who, 3, NULL, &n, NULL, 0);
    struct kinfo_proc *p = malloc(n += 65536);
    if (p && !sysctl(who, 3, p, &n, NULL, 0)) for (size_t i = 0; i < n / sizeof *p; i++)
        if ((p[i].ki_flag & P_KPROC) && !cpuset_getaffinity(CPU_LEVEL_WHICH, CPU_WHICH_TID, p[i].ki_tid, sizeof now_, &now_) && CPU_COUNT(&now_) > 1)
            moved += !cpuset_setaffinity(CPU_LEVEL_WHICH, CPU_WHICH_TID, p[i].ki_tid, sizeof s, &s);
    free(p);
    return moved;
}

static bool network_up(void)
{
    struct ifaddrs *all, *a;
    struct ifreq r = { 0 };
    for (int i = 0; i < 50 && !*port; i++, usleep(100000)) {
        if (getifaddrs(&all)) continue;
        for (a = all; a && !*port; a = a->ifa_next)
            if (a->ifa_addr && a->ifa_addr->sa_family == AF_LINK && (!strncmp(a->ifa_name, "genet", 5) || !strncmp(a->ifa_name, "vtnet", 5))) snprintf(port, sizeof port, "%s", a->ifa_name);
        freeifaddrs(all);
    }
    int s = socket(AF_INET6, SOCK_DGRAM, 0);
    if (!*port || s < 0) return false;
    snprintf(r.ifr_name, sizeof r.ifr_name, "%s", port);
    /* FreeBSD leaves IPv6 off on a new port. Before it goes up, so that it gets its address then */
    struct in6_ndireq six = { 0 };
    snprintf(six.ifname, sizeof six.ifname, "%s", port);
    bool ok = !ioctl(s, SIOCGIFINFO_IN6, &six);
    six.ndi.flags = (six.ndi.flags & ~(unsigned)ND6_IFF_IFDISABLED) | ND6_IFF_AUTO_LINKLOCAL;
    ok = ok && !ioctl(s, SIOCSIFINFO_IN6, &six) && !ioctl(s, SIOCGIFFLAGS, &r);
    r.ifr_flags |= IFF_UP;
    ok = ok && !ioctl(s, SIOCSIFFLAGS, &r);
    close(s);
    return ok;
}

static void give_usb(void)   /* a DAC plugged in later gets a new file that belongs to us: hand it over */
{
    glob_t g;
    struct stat st;
    if (!glob("/dev/ugen*.*", 0, NULL, &g))
        for (size_t i = 0; i < g.gl_pathc; i++)
            if (!stat(g.gl_pathv[i], &st) && st.st_uid != RX_USER) chown(g.gl_pathv[i], RX_USER, RX_USER);
    globfree(&g);
}

static bool hub(void)   /* does the Pi 4's own hub, on its USB chip, still answer? If not, the chip has stopped */
{
    glob_t g;
    bool found = false;
    if (!glob("/dev/ugen*.*", 0, NULL, &g))
        for (size_t i = 0; i < g.gl_pathc && !found; i++) {
            struct usb_device_info info;
            int fd = open(g.gl_pathv[i], O_RDWR | O_CLOEXEC);
            uint8_t status[2];
            struct usb_ctl_request ask = { .ucr_data = status, .ucr_request = { .bmRequestType = UT_READ_DEVICE, .bRequest = UR_GET_STATUS, .wLength = { 2, 0 } } };
            found = fd >= 0 && !ioctl(fd, USB_GET_DEVICEINFO, &info) && info.udi_vendorNo == 0x2109 && info.udi_productNo == 0x3431 && !ioctl(fd, USB_DO_REQUEST, &ask);
            if (fd >= 0) close(fd);
        }
    globfree(&g);
    return found;
}

static pid_t ask_hub(void)   /* in a program of its own: FreeBSD may keep it waiting for seconds, and the watchdog has to be fed */
{
    pid_t p = fork();
    if (!p) _exit(!hub());
    return p;
}

enum { CORES = 8 };
static struct { double all, clock; char from[200]; } core[CORES];   /* since the last call, a second; [0].from has the devices too: they are all on core 0, but the network's with layout=ode */
static int cores;

static void by_core(double seconds)
{
    static unsigned long now_[1024][2], was[CORES][2];   /* the kernel's MAXCPU */
    size_t n = sizeof now_;
    cores = sysctlbyname("hw.intr_by_cpu", now_, &n, NULL, 0) ? 0 : (int)num("hw.ncpu");
    if (cores > CORES) cores = CORES;
    for (int c = 0; c < cores; c++) {
        core[c].all = (double)(now_[c][0] - was[c][0]) / seconds;
        core[c].clock = (double)(now_[c][1] - was[c][1]) / seconds;
        memcpy(was[c], now_[c], sizeof was[c]);
    }
}

/* Since the last call: the total a second, and the three busiest as "xhci0:100,cpu1:timer:50". */
static double interrupts(double seconds, char *top, size_t cap)
{
    static unsigned long *was, *is;
    static size_t bytes;
    size_t n = 0, k = 0;
    double sum = 0, most[3] = { 0 };
    const char *who[3] = { 0 };
    top[0] = 0;
    if (sysctlbyname("hw.intrcnt", NULL, &n, NULL, 0) || sysctlbyname("hw.intrnames", NULL, &k, NULL, 0)) return -1;
    if (n > bytes) {   /* the first time, or a new device */
        free(was); free(is);
        was = calloc(1, n); is = calloc(1, n);
        bytes = was && is ? n : 0;
    }
    char *names = calloc(1, k + 1);
    if (!bytes || !names || (memcpy(was, is, bytes), sysctlbyname("hw.intrcnt", is, &n, NULL, 0)) || sysctlbyname("hw.intrnames", names, &k, NULL, 0)) { free(names); return -1; }
    char *p = names;
    by_core(seconds);
    for (int c = 0; c < CORES; c++) core[c].from[0] = 0;
    for (size_t i = 0; i < n / sizeof *is && p < names + k; i++, p += strlen(p) + 1) {
        double each = (double)(is[i] - was[i]) / seconds;
        sum += each;
        if (each >= .05 && !strstr(p, "-ic_timer")) {   /* the clock is counted by core */
            int c = 0, skip = 0;
            if (sscanf(p, "cpu%d:%n", &c, &skip) != 1 || !skip || c < 0 || c >= CORES) c = skip = 0;
            char s[33];   /* "gic0,s51: xhci0", then spaces */
            snprintf(s, sizeof s, "%s", p + skip);
            for (size_t j = strlen(s); j && s[j - 1] == ' '; ) s[--j] = 0;
            const char *word = strrchr(s, ' ');
            size_t l = strlen(core[c].from);
            snprintf(core[c].from + l, sizeof core[c].from - l, ", %s %.1f", word ? word + 1 : s, each);
        }
        for (int t = 0; t < 3; t++) if (each > most[t]) {
            for (int j = 2; j > t; j--) { most[j] = most[j - 1]; who[j] = who[j - 1]; }
            most[t] = each; who[t] = p;
            break;
        }
    }
    for (int t = 0; t < 3 && most[t] >= .5; t++) {
        char s[16]; size_t j = 0;
        for (const char *c = who[t]; *c && j < 14; c++) if (*c > ' ' && *c <= '~') s[j++] = *c;
        s[j] = 0;
        size_t l = strlen(top);
        snprintf(top + l, cap - l, "%s%s:%.0f", l ? "," : "", s, most[t]);
    }
    free(names);
    return sum;
}

static int programs(void)   /* the kernel's own left out */
{
    int who[] = { CTL_KERN, KERN_PROC, KERN_PROC_PROC }, c = 0;
    static struct kinfo_proc p[256];
    size_t n = sizeof p;
    if (sysctl(who, 3, p, &n, NULL, 0)) return -1;
    for (size_t i = 0; i < n / sizeof *p; i++) c += !(p[i].ki_flag & P_KPROC);
    return c;
}

static int numbers[2] = { -1, -1 };   /* a pipe: these figures, for the receiver to pass on. ETA shows them beside the DAC's name: 64 letters a line, no spaces */

static void report(double seconds, double ready, bool log)
{
    char t[160], top[65];
    double each = interrupts(seconds, top, sizeof top), page = getpagesize() / 1048576.;
    double used = (double)(num("vm.stats.vm.v_page_count") - num("vm.stats.vm.v_free_count") - num("vm.stats.vm.v_inactive_count")) * page;
    int k = snprintf(t, sizeof t, "interrupts/s:%.0f,memory:%.1fMB,programs:%d", each, used, programs());
    if (cores && ready > 0 && now() - ready > 60) for (int c = 0; c < cores; c++) k += snprintf(t + k, sizeof t - (size_t)k, "%s%.0f", c ? "+" : ",cores:", core[c].all);
    else if (ready > 0 && small) k += snprintf(t + k, sizeof t - (size_t)k, ",started-in:%.1fs", ready);
    snprintf(t + k, sizeof t - (size_t)k, " %s", top);
    write(numbers[1], t, strlen(t));   /* full: the receiver is busy */
    if (log) {
        say("%.0f s: %s spare-dma-pages:%ld\n", now(), t, num("hw.busdma.total_bpages"));
        for (int c = 0; c < cores; c++) say("%.0f s: core %d: %.1f a second: clock %.1f%s\n", now(), c, core[c].all, core[c].clock, core[c].from);
        keep();
    }
}

static pid_t start_receiver(int *alive, int *words)
{
    int a[2], w[2];
    char ms[8];
    if (pipe2(a, O_CLOEXEC | O_NONBLOCK) || pipe2(w, O_CLOEXEC | O_NONBLOCK)) return -1;
    snprintf(ms, sizeof ms, "%d", opt.buffer_ms);
    pid_t pid = fork();
    if (!pid) {
        fcntl(w[1], F_SETFL, 0);
        if (dup2(numbers[0], 0) < 0 || dup2(w[1], 1) < 0 || dup2(w[1], 2) < 0) _exit(126);
        int m = up_fd < 0 ? -1 : fcntl(up_fd, F_DUPFD, 10);   /* before 3 and 4 are taken */
        if (a[1] == 3 ? fcntl(3, F_SETFD, 0) : dup2(a[1], 3) < 0) _exit(126);
        if (m >= 0) { if (dup2(m, UPDATE_FD) < 0) _exit(126); close(m); } else close(UPDATE_FD);
        if (opt.sound_core >= 0) on_core(opt.sound_core);
        const char *path = small ? "/receiver" : "/usr/local/sbin/receiver";
        execl(path, "receiver", port, opt.name, ms, emulator ? "emulator" : NULL, (char *)NULL);
        _exit(127);
    }
    close(a[1]); close(w[1]);
    if (pid < 0) { close(a[0]); close(w[0]); return -1; }
    *alive = a[0]; *words = w[0];
    return pid;
}

static void keep_awake(void)   /* every core but the sound's: a program that only runs when nothing else wants to */
{
    for (int c = 0; c < num("hw.ncpu"); c++) if (c != opt.sound_core && !fork()) {
        on_core(c);
        struct rtprio r = { RTP_PRIO_IDLE, 0 };
        if (rtprio(RTP_SET, 0, &r)) _exit(1);
        for (;;) __asm__ volatile("yield");
    }
}

static bool pass_on(int fd)   /* what the receiver says, onto the card */
{
    static size_t total;
    char b[1024];
    ssize_t n = read(fd, b, sizeof b - 1);
    if (n <= 0) return false;
    b[n] = 0;
    if ((total += (size_t)n) < 200000) { say("%.1f s: %s", now(), b); keep(); }   /* never fills the card */
    return true;
}

static void restart(const char *why)
{
    say("%.0f s: %s: starting again\n", now(), why);
    keep();
    if (out) fclose(out);
    if (small) unmount("/card", 0);
    reboot(RB_AUTOBOOT);
}

static int dog = -1;
static sbintime_t patience = 8 * SBT_1S;   /* FreeBSD makes it 2^33 ns; the Pi's can do 15 s at most, and 10 s would become 17 */
static void feed(void) { if (dog >= 0) ioctl(dog, WDIOC_SETTIMEOUT, &patience); }   /* not WDIOC_PATPAT: 15.1 has it in its header only */

int main(void)
{
    small = getpid() == 1;
    char v[256] = "", m[128] = "";
    size_t n = sizeof m - 1;
    if (small) {
        int fd = open("/dev/console", O_RDWR);
        for (int i = 0; i < 3; i++) dup2(fd, i);
        dog = open("/dev/fido", O_RDWR | O_CLOEXEC);   /* first of all: a new system on trial that gets stuck has to end by itself */
        if (dog >= 0 && ioctl(dog, WDIOC_SETTIMEOUT, &patience)) { close(dog); dog = -1; }
        for (int i = 0; i < 40 && !mount_card("/dev/mmcsd0s1"); i++) { feed(); usleep(500000); }
        feed();
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    bool other_was = small && other_noted("/card/RESULTS.TXT");
    out = fopen(small ? "/card/RESULTS.TXT" : "/boot/efi/RESULTS.TXT", "a");
    sysctlbyname("hw.fdt.model", m, &n, NULL, 0); n = sizeof v - 1;
    sysctlbyname("kern.ident", v, &n, NULL, 0);
    emulator = strstr(m, "dummy-virt") != NULL;
    say("\nBETA OS, music card\n%s, kernel %s, clock %ld, cores %ld, started in %.1f s\n", m, v, num("kern.hz"), num("hw.ncpu"), now());
    if (!out) failed("can't write to the card");
    find_light(m);
    find_red(m);
    if (num("hw.ncpu") >= 4) { opt.ode = 1; opt.sound_core = 3; }   /* ODE's layout, the best of seven ways */
    read_options(small ? "/card/BETA.TXT" : "/boot/efi/BETA.TXT");
    if (small) {
        if (!set("hw.usb.owner_collects", 1) || !set("kern.eventtimer.quietcpu", opt.sound_core > 0 ? opt.sound_core : -1) || !set("kern.timecounter.alloweddeviation", 0)) failed("no such switch");
        if (!set("hw.genet.rx_group_us", 8000)) failed("no network groups");
        if (!set("net.link.ether.owner_collects", 1)) failed("no collecting from the network");
        set("net.inet6.ip6.dad_count", 0);
        if (!network_up()) failed("network port");
        usb_on_core_0();
        if (opt.ode) say("layout=ode: %d network interrupts on core 2, %d kernel threads kept to cores 0 and 1\n", net_on_core(2), kernel_off(2));
    } else if (!network_up()) failed("network port");
    if (opt.busy) keep_awake();
    if (opt.sound_core >= 0) on_core(opt.ode);
    say("settings: name %s, buffer %d ms, sound core %d, others busy %d, port %s\n", opt.name, opt.buffer_ms, opt.sound_core, opt.busy, port);
    keep();
    if (pipe2(numbers, O_CLOEXEC | O_NONBLOCK)) failed("pipe");

    feed();
    if (small) update_open();
    if (small && opt.other && other_was) say("the other system has had its start: not again\n");
    if (small) say("watchdog: %s\n", dog >= 0 ? "on" : "none");
    pid_t rx = -1, asked = -1;
    int alive = -1, words = -1, reports = 0;
    bool good = false, noted = false, had_hub = false, answer = false;
    double heard = 0, retry = 0, count_from = 0, ready = 0, fine = 0, well = 0, next_log = 0;
    for (double t, second = 0;; usleep(ok && good ? 1000000 : 100000)) {
        t = now();
        light(ok && good);
        if (!good) give_usb();
        if (words >= 0) while (pass_on(words)) {}
        if (t - second < .9) continue;
        second = t;
        feed();
        give_usb();
        int st;
        for (pid_t p; (p = waitpid(-1, &st, WNOHANG)) > 0;) if (p == rx) {
            while (pass_on(words)) {}
            say("%.0f s: the receiver stopped: %s %d\n", t, WIFSIGNALED(st) ? "signal" : "exit", WIFSIGNALED(st) ? WTERMSIG(st) : WEXITSTATUS(st));
            keep();
            close(alive); close(words);
            rx = words = -1; good = false; retry = t + 1;
        } else if (p == asked) {
            answer = WIFEXITED(st) && !WEXITSTATUS(st);
            had_hub |= answer;
            asked = -1;
        } else if (p == writer) update_ended(st);
        const char *again = small ? update_step(t) : NULL;
        if (again) restart(again);
        if (small && opt.other && !other_was && t >= opt.other) {
            other_was = true;
            const char *why = other_next();
            if (why) { say("FAIL the other system: %s\n", why); keep(); } else restart(OTHER_NOTE);
        }
        if (rx < 0 && t >= retry) {
            rx = start_receiver(&alive, &words);
            heard = t; retry = t + 1;
        } else if (rx > 0) {
            char b[64];
            ssize_t k = read(alive, b, sizeof b);
            if (k > 0) {
                heard = t;
                bool g = b[k - 1] == 'd';
                if (g != good || !count_from) { char top[65]; interrupts(1, top, sizeof top); count_from = t; next_log = 0; }
                if (g && !ready) ready = t;
                good = g;
            } else if (t - heard > HANG_S) { say("%.0f s: the receiver hangs: stopping it\n", t); keep(); kill(rx, SIGKILL); heard = t; good = false; }
        }
        /* USB_GONE_S from the last sign that both the chip and the receiver were well, so never twice within that time */
        if (good) fine = t;
        else if (answer && t - heard <= 3) fine = t;
        else if (had_hub && !answer && t - fine >= USB_GONE_S) restart("USB has stopped");   /* no answer yet leaves the last one standing */
        if (asked < 0 && !(good && had_hub)) asked = ask_hub();
        if (count_from > 0 && t - count_from >= COUNT_S) {
            bool log = opt.log || t >= next_log;
            report(t - count_from, ready, log);
            if (log) next_log = t + (++reports < 3 ? 50 : 600);
            count_from = now();
        }
        if (rx < 0 || t - heard > 3 || !*port) well = t;
        if (!noted && t - well >= 20) {   /* also without a DAC: what counts is that system and receiver run */
            noted = true;
            if (small) say("#### the small kernel runs; next start: %s\n", once_set() == 1 ? "a trial" : "this system");
            messages("BETA OS, music card");
            keep();
            count_from = now(); { char top[65]; interrupts(1, top, sizeof top); }
        }
    }
}
