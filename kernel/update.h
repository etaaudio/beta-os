/* The starter's part of an update over the network. The receiver has no rights: it only fills this memory and asks. The starter believes nothing in it:
 * it copies the header, checks its signature, writes to the unused place, and trusts only what it reads back from the card. After card.h, once.h
 * and place.h.   SPDX-License-Identifier: MIT */
#include <sys/mman.h>
#include <sys/wait.h>
#include <kenv.h>
#include <stdlib.h>
#include "../rx/update_shared.h"

enum { TRIAL_S = 180 };

/* From update_header.c. NULL: signed by one of our keys, for this system and board, and newer than what runs. Fills in the system's length and SHA-256. */
const char *update_header(const uint8_t *h, size_t *len, uint8_t sha[32]);

static struct update_shared *up;
static int up_fd = -1;
static pid_t writer = -1;
static char other;         /* the place that isn't running; 0: this card has no two places */
static bool trial;
static double restart_at;

static void update_open(void)
{
    char how[32] = "", here = running_place();
    if (here == '?') { say("updates over the network: no, this card has one place for the system\n"); return; }
    trial = kenv(KENV_GET, "eta_trial", how, sizeof how) > 0;
    /* sealed: or the receiver could make it shorter, and reading past its end would kill us */
    up_fd = memfd_create("update", MFD_CLOEXEC | MFD_ALLOW_SEALING);
    void *m = up_fd < 0 || ftruncate(up_fd, sizeof *up) || fcntl(up_fd, F_ADD_SEALS, F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_SEAL) ? MAP_FAILED
        : mmap(NULL, sizeof *up, PROT_READ | PROT_WRITE, MAP_SHARED, up_fd, 0);
    if (m == MAP_FAILED) { say("FAIL no memory for updates\n"); return; }
    up = m;
    other = here == 'a' ? 'b' : 'a';
    up->state = trial ? UP_TRIAL : UP_READY;
    say("updates over the network: yes; system %c, %s\n", here, trial ? "ON TRIAL" : "the usual one");
}

static void update_failed(const char *why)
{
    snprintf(up->why, sizeof up->why, "%s", why);
    up->state = UP_FAILED;
    say("update: %s\n", why);
    keep();
}

static void write_it(void)   /* a process of its own, so that the watchdog gets fed meanwhile */
{
    uint8_t h[UPDATE_HEADER], sha[32];
    size_t len;
    memcpy(h, up->header, sizeof h);
    const char *why = update_header(h, &len, sha);
    if (!why && len > sizeof up->system) why = "it doesn't fit";
    if (!why) why = write_place(other, up->system, len, sha);
    if (why) snprintf(up->why, sizeof up->why, "%s", why);
    _exit(!!why);
}

static void update_ended(int st)   /* the writer has */
{
    writer = -1;
    char why[sizeof up->why];
    memcpy(why, up->why, sizeof why); why[sizeof why - 1] = 0;
    if (!WIFEXITED(st) || WEXITSTATUS(st)) { update_failed(*why ? why : "the writing broke off"); return; }
    if (!try_once(other, "update") || once_set() != 1) { update_failed("can't set the mark for one start"); return; }
    up->state = UP_WRITTEN;
    restart_at = now() + 3;   /* time to tell the computer */
    say("update: written and checked; next start: system %c, once\n", other);
    keep();
}

/* Once a second. Not NULL: start again, for this reason. */
static const char *update_step(double t)
{
    if (!up) return NULL;
    if (restart_at > 0 && t >= restart_at) return "an update to try";
    uint32_t ask = atomic_exchange(&up->ask, UP_NOTHING);
    if (trial) {
        if (ask == UP_KEEP) {
            if (!make_usual(running_place())) return "can't make the new system the usual one";
            trial = false;
            up->state = UP_KEPT;
            say("update: kept, system %c is the usual one now\n", running_place());
            keep();
        } else if (t > TRIAL_S) return "nobody kept the new system";
    } else if (ask == UP_WRITE && writer < 0 && restart_at <= 0) {
        *up->why = 0;
        up->state = UP_WRITING;
        writer = fork();
        if (!writer) write_it();
        if (writer < 0) update_failed("can't start the writing");
    }
    return NULL;
}
