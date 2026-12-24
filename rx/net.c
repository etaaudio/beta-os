/* The network cable: ETA over UDP, on FreeBSD.   SPDX-License-Identifier: MIT */
#include "net.h"
#include "usb.h"
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

enum { PORT = 47111, HEADERS = 48, LOOK_NS = 250000 };
const char *net_if;
static int fd = -1;
static unsigned index_;
static int mib[CTL_MAXNAME];
static size_t depth = CTL_MAXNAME;   /* 0: this kernel can't, the port sends interrupts */

static void collect(int on)   /* 1: take in what waits in the network port; 0: interrupts again */
{
    if (depth && sysctl(mib, (u_int)depth, NULL, NULL, &on, sizeof on)) depth = 0;
}

bool net_open(uint32_t *max_packet)
{
    int on = 1, room = 1 << 20;
    struct ifreq r = { 0 };
    struct sockaddr_in6 me = { .sin6_len = sizeof me, .sin6_family = AF_INET6, .sin6_port = htons(PORT) };
    struct ipv6_mreq all = { .ipv6mr_multiaddr.s6_addr = { 0xff, 0x02, [15] = 1 }, .ipv6mr_interface = index_ = if_nametoindex(net_if) };
    snprintf(r.ifr_name, sizeof r.ifr_name, "%s", net_if);
    const char *bad = !index_ ? "adapter" : (fd = socket(AF_INET6, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0)) < 0 ? "socket" :
        ioctl(fd, SIOCGIFMTU, &r) ? "packet size" :
        setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &on, sizeof on) ? "IPv6 only" :
        setsockopt(fd, IPPROTO_IPV6, IPV6_DONTFRAG, &on, sizeof on) ? "no splitting" :
        setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &room, sizeof room) ? "receive room" :
        setsockopt(fd, IPPROTO_IPV6, IPV6_JOIN_GROUP, &all, sizeof all) ? "HELLO's group" :
        bind(fd, (struct sockaddr *)&me, sizeof me) ? "port" : NULL;
    if (bad) { printf("receiver: FAIL network open: %s: %s\n", bad, strerror(errno)); if (fd >= 0) close(fd); return false; }
    *max_packet = (uint32_t)r.ifr_mtu - HEADERS;
    if (sysctlnametomib("net.link.ether.collect", mib, &depth)) depth = 0;
    collect(0);
    printf("receiver: the network port %s\n", depth ? "is looked into, no interrupts" : "sends interrupts");
    return true;
}

bool net_next(uint8_t *b, size_t cap, size_t *n, rx_addr *from)
{
    static uint64_t looked;
    for (;;) {
        struct sockaddr_in6 a;
        socklen_t l = sizeof a;
        ssize_t k = recvfrom(fd, b, cap, 0, (struct sockaddr *)&a, &l);
        if (k < 0) {
            uint64_t t = now_ns();
            if (!depth || t - looked < LOOK_NS) return false;
            looked = t;
            collect(1);
            continue;
        }
        if (!IN6_IS_ADDR_LINKLOCAL(&a.sin6_addr) || a.sin6_scope_id != index_) continue;
        *n = (size_t)k;
        memcpy(from->ip, &a.sin6_addr, 16);
        from->scope = a.sin6_scope_id;
        from->port = ntohs(a.sin6_port);
        return true;
    }
}

void rx_send(const rx_addr *to, const uint8_t *b, size_t n)
{
    struct sockaddr_in6 a = { .sin6_len = sizeof a, .sin6_family = AF_INET6, .sin6_port = htons(to->port), .sin6_scope_id = to->scope };
    memcpy(&a.sin6_addr, to->ip, 16);
    if (sendto(fd, b, n, 0, (struct sockaddr *)&a, sizeof a) < 0) return;   /* like a packet lost on the wire: the sender asks again */
}

void net_wait(int ms) { collect(0); poll(&(struct pollfd){ fd, POLLIN, 0 }, 1, ms); }

bool net_cable(void)
{
    struct ifaddrs *all, *a;
    bool in = false;
    if (getifaddrs(&all)) return true;
    for (a = all; a; a = a->ifa_next)
        if (a->ifa_addr && a->ifa_addr->sa_family == AF_LINK && a->ifa_data && !strcmp(a->ifa_name, net_if))
            in = ((struct if_data *)a->ifa_data)->ifi_link_state != LINK_STATE_DOWN;
    freeifaddrs(all);
    return in;
}
