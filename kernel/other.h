/* Another system behind ours on the card: parts 3 and 4. An update that brings one is larger than the memory for it: it is written while it comes,
 * into the empty space only, and checked there. Its two entries for the card's table lie in a sector of ours, the plan, and go into the table last,
 * in one write; until then the Pi knows nothing of it. Our own parts stay as they are. The plan also says that it is still waiting for its start.
 * After card.h, once.h and place.h.   SPDX-License-Identifier: MIT */
#ifndef OTHER_H
#define OTHER_H
#include <sys/ioctl.h>
#include <stdint.h>
#include <stdlib.h>

#ifndef WHOLE_CARD
#define WHOLE_CARD "/dev/mmcsd0"
#endif
enum { TABLE = 446, ENTRY = 16, PLAN_AT = 98 * 2048 };   /* our parts end at 98 MB */
enum { PLAN_WAITS = 48 };                                /* where in the plan: 'a' or 'b': it gets a start once our system there is kept; 0: it had it */
enum { PLAN_TRIAL = 49, PLAN_HALF = 50, PLAN_REMOVED = 52 };   /* how its last start went, one of these; 1: a new one is written over it, not whole; and autoboot_txt's `removed` from just before that start */
enum { TRIAL_OLD = 0 /* an earlier version wrote the plan, which doesn't say */, TRIAL_NONE = 'n', TRIAL_STARTED = 's', TRIAL_FAILED = 'f', TRIAL_STAYED = 'y' };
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

/* ODE stays by writing autoboot.txt into our first part, and goes back to us by removing it. FAT only marks a removed file's entry with 0xE5 in place of
 * its first letter, so the card still shows that ODE was up. Is the file there? `removed`: a number made from the marked entries, 0: none. Our cards are
 * FAT16, whose main folder is one run of sectors; anything else, or a card that can't be read, counts as never written */
static bool autoboot_txt(int fd, uint32_t *removed)
{
    uint8_t b[SECTOR];
    bool there = false;
    *removed = 0;
    if (pread(fd, b, SECTOR, 0) != SECTOR) return false;
    off_t at = (off_t)le32(b + TABLE + 8) * SECTOR;
    if (pread(fd, b, SECTOR, at) != SECTOR || b[510] != 0x55 || b[511] != 0xAA || (b[11] | b[12] << 8) != SECTOR) return false;
    int n = (b[17] | b[18] << 8) * 32 / SECTOR;
    at += (off_t)((b[14] | b[15] << 8) + b[16] * (b[22] | b[23] << 8)) * SECTOR;
    for (uint32_t x = 2166136261u; n-- > 0 && pread(fd, b, SECTOR, at) == SECTOR; at += SECTOR) for (const uint8_t *e = b; e < b + SECTOR; e += 32) {
        if (!*e) return there;   /* nothing was ever behind it */
        if (memcmp(e + 1, "UTOBOOTTXT", 10) || e[11] & 0x18) continue;
        if (*e == 'A') there = true;
        if (*e != 0xE5) continue;
        for (int i = 0; i < 32; i++) x = (x ^ e[i]) * 16777619u;   /* its time is in it: another one gives another number */
        *removed = x | 1;
    }
    return there;
}

/* How the other system's one start went, once we run again: it stayed if autoboot.txt is there, or was removed since. Else it failed */
static char other_went(int fd, const char *plan)
{
    char is = plan[PLAN_TRIAL];
    uint32_t removed;
    if (plan[PLAN_WAITS] || (is != TRIAL_STARTED && is != TRIAL_OLD)) return is;
    return autoboot_txt(fd, &removed) || (removed && removed != le32((const uint8_t *)plan + PLAN_REMOVED)) ? TRIAL_STAYED : TRIAL_FAILED;
}

/* Can it be started when somebody asks? It is whole, doesn't wait for its first start, and its parts are in the card's table as the plan has them */
static bool other_can_start(int fd, const char *plan, uint64_t size)
{
    uint8_t t[SECTOR];
    return !plan[PLAN_WAITS] && !plan[PLAN_HALF] && pread(fd, t, SECTOR, 0) == SECTOR &&
           t[TABLE + 2 * ENTRY + 4] && !other_table(t, (const uint8_t *)plan + 16, size);
}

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
    size_t kernel = le32(f + F_KERNEL), full = (kernel + SECTOR - 1) / SECTOR * SECTOR;
    uint8_t *k = malloc(full);
    if (!k) return "no memory";
    if (!more(from, k, full)) return *code = ETA_UPD_ENOTBEGUN, "it stopped coming";
    SHA256_Update(&all, k, full);
    if (other_plan(fd, t2)) {   /* one that is there gets no start while it is half written over. That it failed once stays known */
        if (t2[PLAN_WAITS] && t2[PLAN_TRIAL] == TRIAL_OLD) t2[PLAN_TRIAL] = TRIAL_NONE;
        t2[PLAN_WAITS] = 0;
        t2[PLAN_HALF] = 1;
        if (!overwrite(fd, (off_t)PLAN_AT * SECTOR, t2)) return "can't write";
    } else t2[PLAN_TRIAL] = TRIAL_NONE;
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
    plan[PLAN_TRIAL] = t2[PLAN_TRIAL] == TRIAL_FAILED ? TRIAL_FAILED : TRIAL_NONE;
    return overwrite(fd, (off_t)PLAN_AT * SECTOR, plan) && overwrite(fd, 0, t) ? NULL : "can't write the table";
}

/* The next restart starts it, once. NULL, or why not */
static const char *other_next(void)
{
    char t[SECTOR], was[SECTOR], plan[SECTOR];
    off_t size = 0;
    int fd = whole_card(&size);
    const char *why = fd < 0 || pread(fd, t, SECTOR, 0) != SECTOR || !other_plan(fd, plan) ? "can't read the card" : !plan[PLAN_WAITS] ? "it isn't whole" : NULL;
    if (!why) {
        memcpy(was, t, SECTOR);
        why = other_table((uint8_t *)t, (uint8_t *)plan + 16, (uint64_t)size / SECTOR);
        uint32_t removed;
        autoboot_txt(fd, &removed);
        for (int i = 0; i < 4; i++) plan[PLAN_REMOVED + i] = (char)(removed >> 8 * i);
        if (!why) plan[PLAN_TRIAL] = TRIAL_STARTED;
        plan[PLAN_WAITS] = 0;   /* first of all: it must never come to a loop */
        if (!overwrite(fd, (off_t)PLAN_AT * SECTOR, plan)) why = "can't write the plan";
        if (!why && memcmp(was, t, SECTOR) && !overwrite(fd, 0, t)) why = "can't write the table";
        if (!why) say("the card's table: %s\n", memcmp(was, t, SECTOR) ? "written, with the card in use" : "has it already");
    }
    if (fd >= 0) close(fd);
    return why ? why : set("hw.restart_part", 3) ? NULL : "this kernel can't start another part";
}

/* The same because somebody asked, after its first start. We don't write autoboot.txt: ODE does at each of its starts, once it is up with a network, and
 * until then taking the power away brings us back. Once it has stayed, the plan stays as it is; before that, it gets to know how this start goes */
static const char *other_asked(void)
{
    char plan[SECTOR];
    off_t size = 0;
    int fd = whole_card(&size);
    const char *why = fd < 0 || !other_plan(fd, plan) ? "can't read the card" : !other_can_start(fd, plan, (uint64_t)size / SECTOR) ? "it can't be started" : NULL;
    if (!why && other_went(fd, plan) != TRIAL_STAYED) {
        uint32_t removed;
        autoboot_txt(fd, &removed);
        for (int i = 0; i < 4; i++) plan[PLAN_REMOVED + i] = (char)(removed >> 8 * i);
        plan[PLAN_TRIAL] = TRIAL_STARTED;
        if (!overwrite(fd, (off_t)PLAN_AT * SECTOR, plan)) why = "can't write the plan";
    }
    if (fd >= 0) close(fd);
    return why ? why : set("hw.restart_part", 3) ? NULL : "this kernel can't start another part";
}

/* From the memory shared with the receiver, which has no rights and isn't believed: what is used is copied first */
static uint32_t writes;   /* the update that is being written: its round in the memory */
static bool from_memory(void *from, uint8_t *to, size_t n)
{
    struct update_shared *m = from;
    for (double heard = now(); n;) {
        uint32_t at = m->taken, there = m->got - at, o = at % UPDATE_MOST;
        if (m->round != writes || there > UPDATE_MOST || now() - heard > 15) return false;   /* another update, or none any more */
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

static bool other_waiting, other_failed, other_ready;   /* looked up at our start, and after an update that failed */
static void other_look(bool trial)
{
    char plan[SECTOR];
    off_t size = 0;
    int fd = whole_card(&size);
    bool there = fd >= 0 && other_plan(fd, plan);
    other_waiting = there && plan[PLAN_WAITS] == running_place();
    char went = there ? other_went(fd, plan) : TRIAL_NONE;
    bool ours_gone = there && !other_waiting && plan[PLAN_WAITS];   /* it came with a system of ours that wasn't kept */
    if (ours_gone && went == TRIAL_OLD) went = TRIAL_NONE;
    if (there && !trial && (ours_gone || went != plan[PLAN_TRIAL])) {
        if (ours_gone) plan[PLAN_WAITS] = 0;
        plan[PLAN_TRIAL] = went;
        if (!overwrite(fd, (off_t)PLAN_AT * SECTOR, plan)) say("FAIL can't write the plan\n");
    }
    other_failed = went == TRIAL_FAILED;
    other_ready = there && other_can_start(fd, plan, (uint64_t)size / SECTOR);
    if (there) say("another system is on this card%s%s%s\n", other_waiting ? ", and gets the next start" : "", other_ready ? ", and can be started" : "", other_failed ? "; its last start failed" : "");
    if (fd >= 0) close(fd);
}
#endif
