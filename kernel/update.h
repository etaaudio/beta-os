/* The starter's part of an update over the network. The receiver has no rights: it only fills this memory and asks. The starter believes nothing in it:
 * it copies the header, checks its signature, writes to the unused place, and trusts only what it reads back from the card. After card.h, once.h
 * and place.h.   SPDX-License-Identifier: MIT */
#include <signal.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <kenv.h>
#include <stdlib.h>
#include "../rx/update_shared.h"

enum { TRIAL_S = 180 };

static struct update_shared *up;
static int up_fd = -1;
static pid_t writer = -1;
static char other;         /* the place that isn't running; 0: this card has no two places */
static bool trial;
static double kept_at;
#include "other.h"
static double restart_at;
static const char *restart_why;

static void look_for_other(void)
{
    other_look(trial);
    up->no_way_back = other_failed;
    up->other = other_waiting ? OTHER_WAITS : other_ready ? OTHER_READY : OTHER_NONE;
}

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
    look_for_other();
    up->state = trial ? UP_TRIAL : UP_READY;
    say("updates over the network: yes; system %c, %s\n", here, trial ? "ON TRIAL" : "the usual one");
}

static bool other_waits(double t)   /* the other system's turn: not on trial, and ETA has heard that ours is kept */
{
    bool yes = other_waiting && !trial && t >= 30 && t >= kept_at + 10 && writer < 0 && restart_at <= 0;
    if (yes) { other_waiting = false; up->other = OTHER_NONE; }
    return yes;
}

static void update_failed(const char *why)
{
    if (!up->refused) up->refused = ETA_UPD_EWRITE;
    snprintf(up->why, sizeof up->why, "%s", why);
    up->state = UP_FAILED;
    say("update: %s\n", why);
    keep();
}

static void write_it(void)   /* a process of its own, so that the watchdog gets fed meanwhile */
{
    eta_update u;   /* a copy, checked: what the memory says after this no longer counts */
    int bad = update_check(up->header, &u);
    const char *why = bad ? "not a newer system signed for this one" : write_place(other, up->system, u.length, u.sha256);
    if (why) snprintf(up->why, sizeof up->why, "%s", why);
    _exit(!!why);
}

static void take_it(void)   /* the same for a large one, while it comes */
{
    eta_update u;
    uint32_t code = ETA_UPD_EWRITE;
    const char *why = update_check(up->header, &u) || u.length <= UPDATE_MOST ? "not a newer system signed for this one" : other_take(up, &u, other, &code);
    if (why) { snprintf(up->why, sizeof up->why, "%s", why); up->refused = code; }
    _exit(!!why);
}

static void begin_writing(void (*how)(void))
{
    if (writer > 0) { kill(writer, SIGKILL); waitpid(writer, NULL, 0); }
    *up->why = 0;
    up->refused = up->taken = 0;
    writes = up->round;
    writer = fork();
    if (!writer) how();
    if (writer < 0) update_failed("can't start the writing");
}

static void update_ended(int st)   /* the writer has */
{
    writer = -1;
    if (writes != up->round) {   /* somebody broke that one off and began another, which this says nothing about */
        up->refused = 0;
        say("update: the one before was broken off\n");
        look_for_other();
        return;
    }
    char why[sizeof up->why];
    memcpy(why, up->why, sizeof why); why[sizeof why - 1] = 0;
    if (!WIFEXITED(st) || WEXITSTATUS(st)) { update_failed(*why ? why : "the writing broke off"); look_for_other(); return; }
    if (!try_once(other, "update") || once_set() != 1) { update_failed("can't set the mark for one start"); return; }
    up->state = UP_WRITTEN;
    restart_at = now() + 3;   /* time to tell the computer */
    restart_why = "an update to try";
    say("update: written and checked; next start: system %c, once\n", other);
    keep();
}

static bool update_large(void)
{
    eta_update u;
    return eta_update_parse(up->header, ETA_UPD_HDR, &u) || u.length > UPDATE_MOST;   /* one that can't be read: take_it says so */
}

/* Once a second. Not NULL: start again, for this reason. */
static const char *update_step(double t)
{
    if (!up) return NULL;
    if (restart_at > 0 && t >= restart_at) return restart_why;
    uint32_t ask = atomic_exchange(&up->ask, UP_NOTHING);
    if (trial) {
        if (ask == UP_KEEP) {
            if (!make_usual(running_place())) return "can't make the new system the usual one";
            trial = false;
            kept_at = t;
            up->state = UP_KEPT;
            say("update: kept, system %c is the usual one now\n", running_place());
            keep();
        } else if (t > TRIAL_S) return "nobody kept the new system";
    } else if (ask == UP_TAKE && restart_at <= 0 && update_large()) {   /* else an ordinary one was begun instead, before we got here */
        say("update: a large one, with another system in it\n");
        up->other = OTHER_NONE;   /* it may be written over */
        begin_writing(take_it);
        if (writer > 0) up->state = UP_READY;
    } else if (ask == UP_WRITE && restart_at <= 0) {
        up->state = UP_WRITING;
        say("update: all of it is here; writing system %c\n", other);
        begin_writing(write_it);
    } else if (ask == UP_SWITCH && restart_at <= 0) {   /* the card says whether it can be, not the receiver */
        const char *why = writer > 0 ? "an update is being written" : other_asked();
        up->state = why ? UP_NOT_SWITCHED : UP_SWITCHED;
        if (!why) { restart_at = now() + 3; restart_why = "somebody asked for the other system: it gets this start"; }
        say("switch: %s\n", why ? why : "the next start is the other system's, once");
        keep();
    }
    return NULL;
}
