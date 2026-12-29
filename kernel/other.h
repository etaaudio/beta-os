/* Another system behind ours on the card: parts 3 and 4. Whoever wrote it there left a plan in the sector after our own parts: the two entries for
 * the card's table. They go in last, in one write; until then the Pi knows nothing of it. Ours stay as they are. After card.h and once.h.
 * SPDX-License-Identifier: MIT */
#include <sys/ioctl.h>
#include <stdint.h>

#define WHOLE_CARD "/dev/mmcsd0"
#define OTHER_NOTE "the other system gets this start"
enum { TABLE = 446, ENTRY = 16, PLAN_AT = 98 * 2048 };   /* our parts end at 98 MB */

static uint32_t le32(const uint8_t *b) { return b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24; }

/* The new table from the old one and the plan. NULL, or why not. `size`: the card's sectors */
static const char *other_table(uint8_t *t, const uint8_t *plan, uint64_t size)
{
    static const uint8_t none[2 * ENTRY];
    uint8_t *e = t + TABLE, two[2 * ENTRY];
    if (t[510] != 0x55 || t[511] != 0xAA) return "the card has no table";
    if (memcmp(plan, "ETA-OTHER-SYSTEM", 16)) return "none on the card";
    memcpy(two, plan + 16, sizeof two);
    uint64_t ours = (uint64_t)le32(e + ENTRY + 8) + le32(e + ENTRY + 12), a = le32(two + 8), an = le32(two + 12), b = le32(two + ENTRY + 8);
    if (two[4] != 0x0C || two[ENTRY + 4] != 0x0F || !an || ours > PLAN_AT || a <= PLAN_AT || b < a + an || size <= b || size - b > UINT32_MAX) return "its plan doesn't fit this card";
    uint32_t rest = (uint32_t)(size - b);   /* the last one goes to the end of the card */
    for (int i = 0; i < 4; i++) two[ENTRY + 12 + i] = (uint8_t)(rest >> 8 * i);
    if (memcmp(e + 2 * ENTRY, none, sizeof none) && memcmp(e + 2 * ENTRY, two, 12)) return "parts 3 and 4 are something else's";
    memcpy(e + 2 * ENTRY, two, sizeof two);
    return NULL;
}

/* The next restart starts it, once. NULL, or why not */
static const char *other_next(void)
{
    char t[SECTOR], was[SECTOR], plan[SECTOR];
    off_t size = 0;
    int as = (int)num("kern.geom.debugflags");
    if (!set("kern.geom.debugflags", as | 16)) return "the table can't be written";   /* FreeBSD guards the table of a card in use */
    int fd = open(WHOLE_CARD, O_RDWR | O_CLOEXEC);
    const char *why = fd < 0 || ioctl(fd, DIOCGMEDIASIZE, &size) || pread(fd, t, SECTOR, 0) != SECTOR
        || pread(fd, plan, SECTOR, (off_t)PLAN_AT * SECTOR) != SECTOR ? "can't read the card" : NULL;
    if (!why) {
        memcpy(was, t, SECTOR);
        why = other_table((uint8_t *)t, (const uint8_t *)plan, (uint64_t)size / SECTOR);
        if (!why && memcmp(was, t, SECTOR) && !overwrite(fd, 0, t)) why = "can't write the table";
        if (!why) say("the card's table: %s\n", memcmp(was, t, SECTOR) ? "written, with the card in use" : "has it already");
    }
    if (fd >= 0) close(fd);
    set("kern.geom.debugflags", as);
    return why ? why : set("hw.restart_part", 3) ? NULL : "this kernel can't start another part";
}

static bool other_noted(const char *notes)   /* its start is in our notes */
{
    char l[512];
    bool found = false;
    FILE *f = fopen(notes, "r");
    while (f && !found && fgets(l, sizeof l, f)) found = strstr(l, OTHER_NOTE) != NULL;
    if (f) fclose(f);
    return found;
}
