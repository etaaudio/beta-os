/* SPDX-License-Identifier: MIT */
#include "update.h"
#include "eta_proto.h"
#include <string.h>

#define S 1000000000ull
static struct update_shared *m;
static uint8_t owner[16];
static uint64_t last, looked;   /* the last new piece; the last signature checked: not more than one a second, it is slow */
static uint64_t began;          /* this update's first begin */
static uint8_t bad_header[ETA_UPD_HDR], bad_why;   /* the last one refused for good: asked again, the same answer */
static uint8_t good_header[ETA_UPD_HDR];                 /* the last one that was right: begun again, it isn't checked again */
static bool going;

void update_init(struct update_shared *shared) { m = shared; going = false; looked = began = 0; bad_why = 0; }

/* a tag that isn't there has no length either, only no value */
static const uint8_t *field(const eta_tlv_index *t, uint8_t tag, size_t n) { return t->v[tag] && t->n[tag] == n ? t->v[tag] : NULL; }
/* as long as pieces keep coming: a large file that brings another system may take longer than 10 minutes on slow Wi-Fi */
static bool receiving(uint64_t now) { return going && now - last < 10 * S; }
static bool switching(uint32_t s) { return s == UP_SWITCHING || s == UP_SWITCHED; }
bool update_busy(uint64_t now)
{
    if (!m) return false;
    uint32_t s = m->state;
    return s == UP_WRITING || s == UP_WRITTEN || switching(s) || receiving(now);
}

bool update_no_way_back(void) { return m && m->no_way_back; }

#define OTHER "ode-os"   /* the only one an update brings so far: kernel/with-other.py */
const char *update_other(void) { return m && m->other == OTHER_READY ? OTHER : NULL; }

/* Starts the other system: the starter does it, and looks at the card itself first. Asked again, the same answer; one that couldn't be stays so until the next start */
static update_answer switch_to(const uint8_t *name, bool playing, uint64_t now)
{
    uint32_t s = m->state;
    uint8_t why = !name || memcmp(name, OTHER, strlen(OTHER)) ? ETA_UPD_ESYSTEM : 0;
    if (!why && switching(s)) return (update_answer){ s == UP_SWITCHING ? ETA_UPD_WRITING : ETA_UPD_WRITTEN, 0, 0 };
    if (!why) why = s == UP_TRIAL || m->other == OTHER_WAITS ? ETA_UPD_ETRIAL : m->other != OTHER_READY ? ETA_UPD_ESYSTEM
                  : playing || update_busy(now) ? ETA_UPD_EBUSY : s == UP_NOT_SWITCHED ? ETA_UPD_EWRITE : 0;
    if (why) return (update_answer){ ETA_UPD_REFUSED, why, 0 };
    m->state = UP_SWITCHING;
    m->ask = UP_SWITCH;
    return (update_answer){ ETA_UPD_WRITING, 0, 0 };
}

static uint8_t begin(const uint8_t *h, const uint8_t *who, bool playing, uint64_t now)   /* 0, or why not */
{
    eta_update u;
    uint32_t s = m->state;
    if (s == UP_TRIAL) return ETA_UPD_ETRIAL;
    if (playing || s == UP_WRITING || s == UP_WRITTEN || switching(s) || (receiving(now) && memcmp(owner, who, 16))) return ETA_UPD_EBUSY;
    if (bad_why && !memcmp(bad_header, h, ETA_UPD_HDR)) return bad_why;
    bool known = !memcmp(good_header, h, ETA_UPD_HDR);
    if (!known && looked && now - looked < S) return ETA_UPD_EBUSY;
    if (eta_update_parse(h, ETA_UPD_HDR, &u)) return ETA_UPD_EHEADER;
    if (!known) looked = now;
    int bad = known ? 0 : update_check(h, &u);
    if (bad) { memcpy(bad_header, h, ETA_UPD_HDR); return bad_why = (uint8_t)-bad; }
    memcpy(good_header, h, ETA_UPD_HDR);
    bool anew = memcmp(m->header, h, ETA_UPD_HDR) || s == UP_FAILED || m->got > u.length;
    if (anew) { m->got = 0; began = now; }
    if (!began) began = now;   /* else go on where it stopped */
    memcpy(m->header, h, ETA_UPD_HDR);
    if (anew) m->round++;   /* before asking */
    memcpy(owner, who, 16);
    if (u.length <= UPDATE_MOST) m->state = UP_READY;
    else if (anew || (s != UP_READY && s != UP_STARTING)) { m->got = 0; m->state = UP_STARTING; m->ask = UP_TAKE; }   /* somebody has to take it out of the memory */
    last = now;
    going = true;
    return 0;
}

bool update_message(const uint8_t who[16], bool playing, const uint8_t *b, size_t n, uint64_t now, update_answer *a)
{
    eta_tlv_index t;
    if (!m || eta_tlv_index_build(b, n, &t) || !field(&t, ETA_TAG_UPDATE_STEP, 1)) return false;
    const uint8_t *h = field(&t, ETA_TAG_UPDATE_HEADER, ETA_UPD_HDR);
    uint8_t step = *field(&t, ETA_TAG_UPDATE_STEP, 1), why = 0;
    uint32_t s = m->state;
    bool same = h && !memcmp(h, m->header, ETA_UPD_HDR), mine = receiving(now) && !memcmp(owner, who, 16);
    if (step == ETA_UPD_KEEP) {
        const char *v = "beta-os " VERSION;
        const uint8_t *is = field(&t, ETA_TAG_SYSTEM, strlen(v));
        if (!is || memcmp(is, v, strlen(v))) why = ETA_UPD_ENOTBEGUN;
        else if (s == UP_TRIAL) m->ask = UP_KEEP;
        *a = (update_answer){ why ? ETA_UPD_REFUSED : s == UP_TRIAL ? ETA_UPD_WRITING : ETA_UPD_KEPT, why, 0 };
        return true;
    }
    if (step == ETA_UPD_SWITCH) { *a = switch_to(field(&t, ETA_TAG_OTHER_SYSTEM, strlen(OTHER)), playing, now); return true; }
    if (step == ETA_UPD_BEGIN || step == ETA_UPD_END) {
        if (!h) return false;
        if (same && (s == UP_WRITING || s == UP_WRITTEN)) {
            if (step == ETA_UPD_BEGIN) *a = (update_answer){ ETA_UPD_RECEIVING, 0, m->got };   /* all of it is here: a sender that started again asks for the end next */
            else *a = (update_answer){ s == UP_WRITING ? ETA_UPD_WRITING : ETA_UPD_WRITTEN, 0, 0 };
            return true;
        }
    }
    if (step == ETA_UPD_BEGIN) {
        if (!(same && mine && (s == UP_READY || s == UP_STARTING))) why = begin(h, who, playing, now);   /* else a repeat: only answer again */
    } else if (step == ETA_UPD_PIECE) {
        const uint8_t *at = field(&t, ETA_TAG_UPDATE_PLACE, 4);
        uint8_t d[ETA_UPD_PIECE_MAX];
        int k = eta_tlv_join(b, n, ETA_TAG_UPDATE_DATA, d, sizeof d);
        if (!at || !k) return false;
        eta_update u;
        uint32_t got = m->got;
        if (mine && s == UP_FAILED && m->refused) why = (uint8_t)m->refused;
        else if (!mine || (s != UP_READY && s != UP_STARTING) || eta_update_parse(m->header, ETA_UPD_HDR, &u)) why = ETA_UPD_ENOTBEGUN;
        else if (u.length > UPDATE_MOST && (s == UP_STARTING || got + (uint32_t)k - m->taken > UPDATE_MOST)) last = now;   /* no room yet: it comes again */
        else if (k > 0 && eta_get32(at) == got && (uint32_t)k <= u.length - got) {   /* else only say what is wanted */
            uint32_t to = got % UPDATE_MOST, n1 = (uint32_t)k < UPDATE_MOST - to ? (uint32_t)k : UPDATE_MOST - to;
            memcpy(m->system + to, d, n1);
            memcpy(m->system, d + n1, (size_t)k - n1);
            m->got = got + (uint32_t)k;
            last = now;
        }
    } else if (step == ETA_UPD_END) {
        eta_update u;
        if (same && s == UP_FAILED) why = m->refused ? (uint8_t)m->refused : ETA_UPD_EWRITE;
        else if (!same || !mine || eta_update_parse(m->header, ETA_UPD_HDR, &u)) why = ETA_UPD_ENOTBEGUN;
        else if (m->got == u.length) {
            going = false;
            /* before asking: the starter's own word on it comes later. A large one's may be there already */
            if (u.length > UPDATE_MOST) atomic_compare_exchange_strong(&m->state, &(uint32_t){ UP_READY }, UP_WRITING);
            else { m->state = UP_WRITING; m->ask = UP_WRITE; }
            *a = (update_answer){ ETA_UPD_WRITING, 0, 0 };
            return true;
        }
    } else return false;
    *a = (update_answer){ why ? ETA_UPD_REFUSED : ETA_UPD_RECEIVING, why, why ? 0 : m->got };
    return true;
}
