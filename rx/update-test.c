/* The rules of an update with a pretend starter and a network that loses, repeats and mixes up. Run by update-test.sh.   SPDX-License-Identifier: MIT */
#include "update.h"
#include "eta_proto.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define S 1000000000ull
static struct update_shared m;
static uint64_t t = 5 * S;
static uint8_t *file; static size_t len;
static const uint8_t me[16] = { 1 }, you[16] = { 2 };
static bool playing;

static bool say(const uint8_t *who, uint8_t step, const uint8_t *h, uint32_t at, const uint8_t *d, size_t k, const char *sys, update_answer *a)
{
    uint8_t b[1500], p[4];
    eta_ctrl_begin(b, sizeof b, ETA_T_UPDATE, 1);
    eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_UPDATE_STEP, &step, 1);
    if (h) eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_UPDATE_HEADER, h, ETA_UPD_HDR);
    if (sys) eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_SYSTEM, sys, (uint8_t)strlen(sys));
    if (d) {
        eta_put32(p, at); eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_UPDATE_PLACE, p, 4);
        for (size_t i = 0; i < k; i += 255) eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_UPDATE_DATA, d + i, (uint8_t)(k - i < 255 ? k - i : 255));
    }
    return update_message(who, playing, b, (size_t)eta_ctrl_finish(b), t, a);
}
#define IS(st, wh) do { if (a.state != (st) || a.why != (wh)) { printf("line %d: state %d why %d place %u\n", __LINE__, a.state, a.why, a.place); exit(1); } } while (0)

/* One larger than the memory: somebody takes it out while it comes, slowly, and once not at all for a while */
static void large(const char *name)
{
    FILE *f = fopen(name, "rb"); assert(f);
    uint8_t *h = malloc(64 << 20), *d = h + ETA_UPD_HDR; size_t n = fread(h, 1, 64 << 20, f) - ETA_UPD_HDR; fclose(f);
    assert(n > 2 * UPDATE_MOST);
    update_answer a;
    memset(&m, 0, sizeof m); update_init(&m); m.state = UP_READY; t += 20 * S;
    say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0); assert(m.state == UP_STARTING && m.ask == UP_TAKE);
    say(me, ETA_UPD_PIECE, NULL, 0, d, 100, NULL, &a); IS(ETA_UPD_RECEIVING, 0); assert(!a.place);   /* nobody takes it yet */
    m.ask = UP_NOTHING; m.state = UP_READY;
    uint32_t want = 0, held = 0;
    for (uint32_t i = 0; want < n; i++) {
        size_t k = n - want < ETA_UPD_PIECE_MAX ? n - want : ETA_UPD_PIECE_MAX;
        t += 200000;
        say(me, ETA_UPD_PIECE, NULL, want, d + want, k, NULL, &a); IS(ETA_UPD_RECEIVING, 0);
        held += a.place == want; want = a.place;
        assert(m.got - m.taken <= UPDATE_MOST);
        if (i % 40 == 39 && (m.taken || m.got > UPDATE_MOST - 2000)) for (uint32_t j = 0, to = m.got - m.taken > 48000 ? 48000 : m.got - m.taken; j < to; j++, m.taken++) assert(m.system[m.taken % UPDATE_MOST] == d[m.taken]);
    }
    for (; m.taken < n; m.taken++) assert(m.system[m.taken % UPDATE_MOST] == d[m.taken]);
    assert(held && m.got == n);
    say(me, ETA_UPD_END, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_WRITING, 0); assert(m.state == UP_WRITING && m.ask == UP_NOTHING);
    say(you, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0); assert(a.place == n && m.state == UP_WRITING);   /* ETA was started again */
    m.state = UP_WRITTEN; say(me, ETA_UPD_END, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_WRITTEN, 0);
    m.state = UP_FAILED; m.refused = ETA_UPD_ESIZE; t += 20 * S;
    say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0); assert(!m.got && m.ask == UP_TAKE);
    m.state = UP_FAILED; say(me, ETA_UPD_PIECE, NULL, 0, d, 100, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_ESIZE);   /* the card is too small: said at once */
    /* longer than 10 minutes, while pieces keep coming: it goes on where it is, also when the sender begins again */
    memset(&m, 0, sizeof m); update_init(&m); m.state = UP_READY; t += 20 * S;
    say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0);
    m.ask = UP_NOTHING; m.state = UP_READY;
    want = 0;
    for (uint32_t i = 0; want < n; i++) {
        size_t k = n - want < ETA_UPD_PIECE_MAX ? n - want : ETA_UPD_PIECE_MAX;
        t += 20 * S / 1000 * 40;   /* slow: the whole file takes well over 10 minutes */
        say(me, ETA_UPD_PIECE, NULL, want, d + want, k, NULL, &a); IS(ETA_UPD_RECEIVING, 0);
        want = a.place;
        if (m.got - m.taken > UPDATE_MOST / 2) m.taken = m.got;
        if (i == 2000) { uint32_t was = m.got; say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0); assert(m.got == was); }
    }
    assert(m.got == n && t > 700 * S);
    say(me, ETA_UPD_END, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_WRITING, 0);
    printf("ok   a large one over more than 10 minutes goes on\n");
    printf("ok   a large one: %zu bytes, held back %u times\n", n, held);
    free(h);
}

/* "Switch to ODE": the starter is played here, and nothing it wasn't asked for reaches it */
static bool ask(const uint8_t *who, const char *name, update_answer *a)
{
    uint8_t b[100], step = ETA_UPD_SWITCH;
    eta_ctrl_begin(b, sizeof b, ETA_T_UPDATE, 1);
    eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_UPDATE_STEP, &step, 1);
    if (name) eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_OTHER_SYSTEM, name, (uint8_t)strlen(name));
    return update_message(who, playing, b, (size_t)eta_ctrl_finish(b), t, a);
}
static void other(const uint8_t *h)
{
#define NO(name, wh) do { uint32_t was = m.state; assert(ask(me, name, &a)); IS(ETA_UPD_REFUSED, wh); assert(m.ask == UP_NOTHING && m.state == was); } while (0)
    update_answer a;
    update_init(NULL); assert(!update_other() && !ask(me, "ode-os", &a));   /* a card that can't be updated: no answer */
    memset(&m, 0, sizeof m); update_init(&m); m.state = UP_READY; t += 20 * S;
    assert(!update_other()); NO("ode-os", ETA_UPD_ESYSTEM);                       /* none on the card */
    m.other = OTHER_WAITS; assert(!update_other()); NO("ode-os", ETA_UPD_ETRIAL);   /* its first start is still to come */
    m.other = OTHER_READY; assert(!strcmp(update_other(), "ode-os"));
    NO(NULL, ETA_UPD_ESYSTEM); NO("lyte-os", ETA_UPD_ESYSTEM); NO("ode-o", ETA_UPD_ESYSTEM); NO("ode-os 1", ETA_UPD_ESYSTEM);
    m.state = UP_TRIAL; NO("ode-os", ETA_UPD_ETRIAL);                             /* we are on trial ourselves */
    m.state = UP_WRITING; NO("ode-os", ETA_UPD_EBUSY); m.state = UP_WRITTEN; NO("ode-os", ETA_UPD_EBUSY); m.state = UP_READY;
    playing = true; NO("ode-os", ETA_UPD_EBUSY); playing = false;
    say(you, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0); NO("ode-os", ETA_UPD_EBUSY); t += 11 * S;   /* somebody's update comes in */
    assert(!update_busy(t));
    /* a file with another system comes in: from when the starter takes it, the one on the card isn't whole, and that is said before "busy" (SPEC 7.5) */
    say(you, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0); m.other = OTHER_NONE; NO("ode-os", ETA_UPD_ESYSTEM); assert(update_busy(t));
    m.other = OTHER_READY; t += 11 * S;
    ask(me, "ode-os", &a); IS(ETA_UPD_WRITING, 0); assert(m.ask == UP_SWITCH && update_busy(t));   /* and no music any more */
    m.ask = UP_NOTHING; ask(me, "ode-os", &a); IS(ETA_UPD_WRITING, 0); assert(m.ask == UP_NOTHING);   /* not twice */
    say(you, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_EBUSY);
    m.state = UP_SWITCHED; ask(me, "ode-os", &a); IS(ETA_UPD_WRITTEN, 0); assert(m.ask == UP_NOTHING && update_busy(t));
    say(you, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_EBUSY);
    m.state = UP_NOT_SWITCHED; NO("ode-os", ETA_UPD_EWRITE); assert(!update_busy(t));   /* the starter couldn't: music and updates go on */
    say(you, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0);
    puts("ok   the other system: started when asked, and refused when it can't be");
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"); assert(argc > 3 && f);
    file = malloc(32 << 20); len = fread(file, 1, 32 << 20, f) - ETA_UPD_HDR; fclose(f);
    uint8_t *h = file, *d = file + ETA_UPD_HDR, old[ETA_UPD_HDR], bad[ETA_UPD_HDR];
    f = fopen(argv[2], "rb"); assert(f && fread(old, 1, sizeof old, f) == sizeof old); fclose(f);
    update_answer a;
    assert(!say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a) && !update_busy(t) && !update_no_way_back());   /* a card that can't */
    update_init(&m); m.state = UP_READY;
    assert(!update_no_way_back()); m.no_way_back = 1; assert(update_no_way_back());   /* and it keeps nobody from an update: */
    say(me, ETA_UPD_PIECE, NULL, 0, d, 100, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_ENOTBEGUN);
    say(me, ETA_UPD_END, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_ENOTBEGUN);
    playing = true; say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_EBUSY); playing = false;
    say(me, ETA_UPD_BEGIN, old, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_EOLDER);
    say(me, ETA_UPD_BEGIN, old, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_EOLDER);   /* the answer got lost: the same again */
    say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_EBUSY); t += S;   /* one signature a second */
    memcpy(bad, h, sizeof bad); bad[150] ^= 1;
    say(me, ETA_UPD_BEGIN, bad, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_ESIGNATURE); t += S;
    assert(!update_busy(t) && !m.header[0]);
    say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0); assert(update_busy(t));
    say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0);
    t += S; say(you, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_EBUSY);
    say(you, ETA_UPD_PIECE, NULL, 0, d, 100, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_ENOTBEGUN); assert(!m.got);
    say(me, ETA_UPD_END, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0);
    for (int i = 0; i < 80; i++) { t += 8 * S; if (update_busy(t)) say(me, ETA_UPD_PIECE, NULL, m.got, d + m.got, 1, NULL, &a); }   /* a byte every 8 s, for more than 10 minutes: it goes on */
    assert(update_busy(t) && m.got == 80);
    t += 11 * S; assert(!update_busy(t));   /* nothing for 10 s: not busy any more, and music may play */
    say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0); assert(a.place == 80);   /* begun again: it goes on where it was */
    /* a bad network: a fifth is lost each way, some come twice or from elsewhere in the file */
    srand(1); uint32_t want = 0, sent = 0; int paused = 0;
    while (want < len) {
        size_t k = len - want < ETA_UPD_PIECE_MAX ? len - want : ETA_UPD_PIECE_MAX;
        t += 1000000; sent++;
        if (rand() % 5 == 0) continue;
        say(me, ETA_UPD_PIECE, NULL, want, d + want, k, NULL, &a); IS(ETA_UPD_RECEIVING, 0);
        if (rand() % 7 == 0) say(me, ETA_UPD_PIECE, NULL, want, d + want, k, NULL, &a);
        if (rand() % 7 == 0) { uint32_t x = (uint32_t)rand() % (uint32_t)len; if (x != m.got) say(me, ETA_UPD_PIECE, NULL, x, h, 100, NULL, &a); }
        if (rand() % 5) want = a.place;
        if (!paused && want > len / 2) {   /* gone for 11 s: music may play; the receiver starts again; then it goes on where it was */
            uint32_t was = m.got; paused = 1; t += 11 * S; assert(!update_busy(t)); update_init(&m);
            say(me, ETA_UPD_PIECE, NULL, want, d + want, k, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_ENOTBEGUN);
            say(you, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0); assert(a.place == was && was);
            t += 11 * S; say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); assert(a.place == was); want = was;
        }
    }
    assert(m.got == len && !memcmp(m.system, d, len));
    say(me, ETA_UPD_PIECE, NULL, (uint32_t)len, d, 1, NULL, &a); assert(m.got == len);   /* past the end */
    say(me, ETA_UPD_END, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_WRITING, 0); assert(m.ask == UP_WRITE && update_busy(t));
    m.ask = UP_NOTHING; say(me, ETA_UPD_END, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_WRITING, 0); assert(m.ask == UP_NOTHING);   /* not twice */
    t += 30 * S; assert(update_busy(t));
    m.state = UP_FAILED; say(me, ETA_UPD_END, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_EWRITE); assert(!update_busy(t));
    say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_RECEIVING, 0); assert(!a.place);   /* all of it again */
    m.state = UP_WRITTEN; say(me, ETA_UPD_END, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_WRITTEN, 0);
    m.state = UP_TRIAL; t += 20 * S;
    say(me, ETA_UPD_BEGIN, h, 0, NULL, 0, NULL, &a); IS(ETA_UPD_REFUSED, ETA_UPD_ETRIAL);
    say(me, ETA_UPD_KEEP, NULL, 0, NULL, 0, "beta-os 9.9.9", &a); IS(ETA_UPD_REFUSED, ETA_UPD_ENOTBEGUN); assert(m.ask == UP_NOTHING);
    say(me, ETA_UPD_KEEP, NULL, 0, NULL, 0, "beta-os " VERSION, &a); IS(ETA_UPD_WRITING, 0); assert(m.ask == UP_KEEP);
    m.state = UP_KEPT; say(me, ETA_UPD_KEEP, NULL, 0, NULL, 0, "beta-os " VERSION, &a); IS(ETA_UPD_KEPT, 0);
    for (int i = 0; i < 300000; i++) {   /* anything at all */
        uint8_t r[400]; size_t n = (size_t)(rand() % 400); for (size_t j = 0; j < n; j++) r[j] = (uint8_t)rand();
        if (n > 8) { eta_ctrl_begin(r, sizeof r, ETA_T_UPDATE, 1); eta_put16(r + 6, (uint16_t)(n - 8)); }
        m.state = (uint32_t)(1 + rand() % 10); m.other = (uint32_t)(rand() % 3); update_message(me, false, r, n, t += 1000000, &a);
    }
    large(argv[3]);
    other(h);
    printf("ok   update rules: %zu bytes over a bad network in %u pieces\n", len, sent);
}
