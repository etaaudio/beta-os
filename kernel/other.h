/* Another system behind ours on the card: parts 3 and 4. An update that brings one is larger than the memory for it: it is written while it comes,
 * into the empty space only, and checked there. Its two entries for the card's table lie in a sector of ours, the plan, and go into the table last,
 * in one write; until then the Pi knows nothing of it. Our own parts stay as they are. The plan also says that it is still waiting for its start.
 * After card.h, once.h and place.h.   SPDX-License-Identifier: MIT */
#include <sys/ioctl.h>
#include <stdint.h>
#include <stdlib.h>

#define WHOLE_CARD "/dev/mmcsd0"
enum { TABLE = 446, ENTRY = 16, PLAN_AT = 98 * 2048 };   /* our parts end at 98 MB */
enum { PLAN_WAITS = 48 };                                /* where in the plan: 'a' or 'b': it gets a start once our system there is kept; 0: it had it */
/* The front of such an update: "ETA-WITH-OTHER-1", our kernel's length and SHA-256, the number of runs, the two entries, the runs: where on the card, how
 * many sectors, and ZEROS if there is nothing but zeros. Then our kernel, filled up to a sector, and what belongs into the other runs, in order. */
enum { FRONT = 4096, F_KERNEL = 16, F_SHA = 20, F_RUNS = 52, F_PLAN = 56, F_RUN = 88, RUNS = (FRONT - F_RUN) / 8 };
#define ZEROS 0x80000000u

static uint32_t le32(const uint8_t *b) { return b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24; }

/* The new table from the old one and the two entries. NULL, or why not. `size`: the card's sectors */
static const char *other_table(uint8_t *t, const uint8_t *entries, uint64_t size)
{
    static const uint8_t none[2 * ENTRY];
    uint8_t *e = t + TABLE, two[2 * ENTRY];
    if (t[510] != 0x55 || t[511] != 0xAA) return "the card has no table";
    memcpy(two, entries, sizeof two);
    uint64_t ours = (uint64_t)le32(e + ENTRY + 8) + le32(e + ENTRY + 12), a = le32(two + 8), an = le32(two + 12), b = le32(two + ENTRY + 8);
    if (two[4] != 0x0C || two[ENTRY + 4] != 0x0F || !an || ours > PLAN_AT || a <= PLAN_AT || b < a + an) return "its plan is wrong";
    if (size <= b || size - b > UINT32_MAX) return "the card is too small";
    uint32_t rest = (uint32_t)(size - b);   /* the last one goes to the end of the card */
    for (int i = 0; i < 4; i++) two[ENTRY + 12 + i] = (uint8_t)(rest >> 8 * i);
    if (memcmp(e + 2 * ENTRY, none, sizeof none) && (memcmp(e + 2 * ENTRY + 4, two + 4, 1) || memcmp(e + 2 * ENTRY + 8, two + 8, 8) || memcmp(e + 3 * ENTRY + 8, two + ENTRY + 8, 4)))
        return "parts 3 and 4 are something else's";
    memcpy(e + 2 * ENTRY, two, sizeof two);
    return NULL;
}

/* The runs: in order, behind our own parts, on the card, and as much as was sent. NULL, or why not */
static const char *other_runs(const uint8_t *f, uint64_t size, uint64_t length)
{
    uint32_t n = le32(f + F_RUNS), kernel = le32(f + F_KERNEL);
    uint64_t at = PLAN_AT + 1, sent = FRONT + ((uint64_t)kernel + SECTOR - 1) / SECTOR * SECTOR;
    if (memcmp(f, "ETA-WITH-OTHER-1", 16) || !kernel || kernel > 16 << 20 || !n || n > RUNS) return "not an update with another system";
    for (uint32_t i = 0; i < n; i++) {
        uint32_t from = le32(f + F_RUN + 8 * i), many = le32(f + F_RUN + 8 * i + 4);
        if (from < at || !(many & ~ZEROS)) return "its plan is wrong";
        at = (uint64_t)from + (many & ~ZEROS);
        if (at > size) return "the card is too small";
        if (!(many & ZEROS)) sent += (uint64_t)many * SECTOR;
    }
    return sent == length ? NULL : "its plan is wrong";
}

static int whole_card(off_t *size)
{
    int as = (int)num("kern.geom.debugflags");
    set("kern.geom.debugflags", as | 16);   /* FreeBSD guards the table of a card in use */
    int fd = open(WHOLE_CARD, O_RDWR | O_CLOEXEC);
    set("kern.geom.debugflags", as);
    if (fd >= 0 && ioctl(fd, DIOCGMEDIASIZE, size)) { close(fd); fd = -1; }
    return fd;
}

/* The plan, if there is one */
static bool other_plan(int fd, char *plan) { return pread(fd, plan, SECTOR, (off_t)PLAN_AT * SECTOR) == SECTOR && !memcmp(plan, "ETA-OTHER-SYSTEM", 16); }

/* The next n bytes of the update, into memory of our own: false if they don't come */
typedef bool (*other_more)(void *from, uint8_t *to, size_t n);

/* All of it, in the order it comes. Nothing of it counts before its SHA-256 has been compared */
static const char *other_write(int fd, uint64_t size, other_more more, void *from, uint64_t length, const uint8_t want[32], char place, uint32_t *code)
{
    static uint8_t f[FRONT], b[STEP] __aligned(4096), nothing[STEP] __aligned(4096);
    char t[SECTOR], t2[SECTOR], plan[SECTOR] = "ETA-OTHER-SYSTEM";
    uint8_t is[32], sent[32], there[32];
    SHA256_CTX all, data;
    SHA256_Init(&all); SHA256_Init(&data);
    if (!more(from, f, FRONT)) return *code = ETA_UPD_ENOTBEGUN, "it stopped coming";
    SHA256_Update(&all, f, FRONT);
    const char *why = other_runs(f, size, length);
    if (!why) why = pread(fd, t, SECTOR, 0) == SECTOR ? other_table((uint8_t *)t, f + F_PLAN, size) : "can't read the card";
    if (why) { *code = strstr(why, "too small") ? ETA_UPD_ESIZE : ETA_UPD_EDATA; return why; }
    if (other_plan(fd, t2) && (memset(t2, 0, SECTOR), !overwrite(fd, (off_t)PLAN_AT * SECTOR, t2))) return "can't write";   /* one that is there gets no start while it is half written over */
    size_t kernel = le32(f + F_KERNEL), full = (kernel + SECTOR - 1) / SECTOR * SECTOR;
    uint8_t *k = malloc(full);
    if (!k) return "no memory";
    if (!more(from, k, full)) return *code = ETA_UPD_ENOTBEGUN, "it stopped coming";
    SHA256_Update(&all, k, full);
    for (int back = 0; back < 2; back++) for (uint32_t i = 0, n = le32(f + F_RUNS); i < n; i++) {   /* write all, then read what was sent */
        off_t at = (off_t)le32(f + F_RUN + 8 * i) * SECTOR;
        uint32_t many = le32(f + F_RUN + 8 * i + 4);
        for (uint64_t left = (uint64_t)(many & ~ZEROS) * SECTOR; left;) {
            size_t now_ = left < STEP ? (size_t)left : STEP;
            if (many & ZEROS) { if (!back && pwrite(fd, nothing, now_, at) != (ssize_t)now_) return "can't write"; }
            else if (back) {
                if (pread(fd, b, now_, at) != (ssize_t)now_) return "can't read it back";
                SHA256_Update(&data, b, now_);
            } else {
                if (!more(from, b, now_)) return *code = ETA_UPD_ENOTBEGUN, "it stopped coming";
                SHA256_Update(&all, b, now_); SHA256_Update(&data, b, now_);
                if (pwrite(fd, b, now_, at) != (ssize_t)now_) return "can't write";
            }
            at += (off_t)now_; left -= now_;
        }
        if (i + 1 < n) continue;
        if (!back) {
            SHA256_Final(is, &all); SHA256_Final(sent, &data); SHA256_Init(&data);
            if (memcmp(is, want, 32)) { *code = ETA_UPD_EDATA; return "it isn't what was signed"; }
            fsync(fd);
        } else {
            SHA256_Final(there, &data);
            if (memcmp(sent, there, 32)) return "what is on the card is not what was sent";
        }
    }
    if ((why = write_place(place, k, kernel, f + F_SHA))) return why;
    memcpy(plan + 16, f + F_PLAN, 2 * ENTRY);
    plan[PLAN_WAITS] = place;
    return overwrite(fd, (off_t)PLAN_AT * SECTOR, plan) && overwrite(fd, 0, t) ? NULL : "can't write the table";
}

/* The next restart starts it, once. NULL, or why not */
static const char *other_next(void)
{
    char t[SECTOR], was[SECTOR], plan[SECTOR];
    off_t size = 0;
    int fd = whole_card(&size);
    const char *why = fd < 0 || pread(fd, t, SECTOR, 0) != SECTOR || !other_plan(fd, plan) ? "can't read the card" : NULL;
    if (!why) {
        memcpy(was, t, SECTOR);
        why = other_table((uint8_t *)t, (uint8_t *)plan + 16, (uint64_t)size / SECTOR);
        plan[PLAN_WAITS] = 0;   /* first of all: it must never come to a loop */
        if (!overwrite(fd, (off_t)PLAN_AT * SECTOR, plan)) why = "can't write the plan";
        if (!why && memcmp(was, t, SECTOR) && !overwrite(fd, 0, t)) why = "can't write the table";
        if (!why) say("the card's table: %s\n", memcmp(was, t, SECTOR) ? "written, with the card in use" : "has it already");
    }
    if (fd >= 0) close(fd);
    return why ? why : set("hw.restart_part", 3) ? NULL : "this kernel can't start another part";
}

/* From the memory shared with the receiver, which has no rights and isn't believed: what is used is copied first */
static bool from_memory(void *from, uint8_t *to, size_t n)
{
    struct update_shared *m = from;
    static uint8_t header[ETA_UPD_HDR];
    if (!m->taken) memcpy(header, m->header, sizeof header);
    for (double heard = now(); n;) {
        uint32_t at = m->taken, there = m->got - at, o = at % UPDATE_MOST;
        if (memcmp(header, m->header, sizeof header) || there > UPDATE_MOST || now() - heard > 15) return false;   /* another update, or none any more */
        if (!there) { usleep(5000); continue; }
        size_t k = MIN(MIN(n, there), UPDATE_MOST - o);
        memcpy(to, m->system + o, k);
        m->taken = at + (uint32_t)k;
        to += k; n -= k; heard = now();
    }
    return true;
}

static const char *other_take(struct update_shared *m, const eta_update *u, char place, uint32_t *code)
{
    off_t size = 0;
    int fd = whole_card(&size);
    return fd < 0 ? "can't open the card" : other_write(fd, (uint64_t)size / SECTOR, from_memory, m, u->length, u->sha256, place, code);
}

static bool other_waiting;   /* looked up once, at our start */
static void other_look(bool trial)
{
    char plan[SECTOR];
    off_t size = 0;
    int fd = whole_card(&size);
    bool there = fd >= 0 && other_plan(fd, plan);
    other_waiting = there && plan[PLAN_WAITS] == running_place();
    if (there && !trial && !other_waiting && plan[PLAN_WAITS]) {   /* it came with a system of ours that wasn't kept */
        plan[PLAN_WAITS] = 0;
        if (!overwrite(fd, (off_t)PLAN_AT * SECTOR, plan)) say("FAIL can't write the plan\n");
    }
    if (there) say("another system is on this card%s\n", other_waiting ? ", and gets the next start" : "");
    if (fd >= 0) close(fd);
}
