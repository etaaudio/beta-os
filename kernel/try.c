/* First program of a test card: does "try once" work on this machine? Plays nothing. It goes through its steps by itself, over several starts, and
 * writes to RESULTS.TXT. Only one step needs a hand: a system that hangs, until the power is taken off and on.   SPDX-License-Identifier: MIT */
#include <sys/param.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <kenv.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include "once.h"
#include "card.h"
#include "place.h"

static const struct { char from, to; const char *how, *what; } todo[] = {   /* what the usual system does at each step */
    { 'a', 'b', "good", "a good system, not kept" },
    { 'a', 'b', "panic", "a system that panics" },
    { 'a', 'b', "keep", "a good system, kept" },
    { 'b', 'a', "hang", "a system that hangs" },   /* the other way round, as a second update is */
    { 'b', 0, NULL, NULL },
};

static int step(int set)   /* kept on the card; set < 0: only read */
{
    int n = 0;
    FILE *f = fopen("/card/STEP.TXT", set < 0 ? "r" : "w");
    if (!f) return 0;
    if (set < 0) fscanf(f, "%d", &n); else { fprintf(f, "%d\n", n = set); fflush(f); fsync(fileno(f)); }
    fclose(f);
    return n;
}

static void again(void)
{
    keep();
    fclose(out); out = NULL;
    unmount("/card", 0);
    reboot(RB_AUTOBOOT);
}

static void end(const char *how)
{
    say("%s\nTHE END. Take the power off and put the card into the computer.\n", how);
    keep();
    for (;;) pause();
}

static void sum(const uint8_t *m, size_t n, uint8_t *sha) { SHA256_CTX c; SHA256_Init(&c); SHA256_Update(&c, m, n); SHA256_Final(sha, &c); }

static void writing(void)   /* a runs. b is emptied, so it can only start later if the writing works */
{
    enum { ROOM = 16 << 20 };
    uint8_t *m = calloc(1, ROOM + 1), sha[32], bad[32];
    int fd = open("/card/boot/a/kernel", O_RDONLY);
    sum(m, ROOM, sha);
    const char *e = write_place('b', m, ROOM, sha);
    if (e) end("FAILED: can't empty the other place");
    say("ok     emptied the other place\n");
    if (fd < 0 || read(fd, m, ROOM) != ROOM) end("FAILED: can't read the system");
    close(fd);
    sum(m, ROOM, sha);
    memcpy(bad, sha, 32); bad[31] ^= 1;
    if (!write_place('a', m, ROOM, sha)) end("FAILED: it wrote over the running system");
    if (!write_place('b', m, ROOM + 1, sha)) end("FAILED: it took a system that is too long");
    if (!write_place('b', m, ROOM - 4097, bad)) end("FAILED: it took a system that isn't the right one");
    say("ok     refused the running place, one too long, and a wrong one\n");
    double t = now();
    if ((e = write_place('b', m, ROOM, sha))) { say("%s\n", e); end("FAILED: can't write the system"); }
    say("ok     wrote 16 MB and checked it on the card, in %.1f s\n", now() - t);
    free(m);
    keep();
}

int main(void)
{
    char trial[32] = "", model[128] = "";
    size_t n = sizeof model - 1;
    int fd = open("/dev/console", O_RDWR), one = 1;
    for (int i = 0; i < 3; i++) dup2(fd, i);
    for (int i = 0; i < 40 && !mount_card("/dev/mmcsd0s1"); i++) usleep(500000);
    setvbuf(stdout, NULL, _IOLBF, 0);
    out = fopen("/card/RESULTS.TXT", "a");
    sysctlbyname("hw.fdt.model", model, &n, NULL, 0);
    if (kenv(KENV_GET, "eta_trial", trial, sizeof trial) < 0) *trial = 0;
    char here = running_place();
    int at = step(-1), last = (int)(sizeof todo / sizeof *todo) - 1, mark = once_set();
    if (!out) printf("FAIL can't write to the card\n");
    say("\n#### start: %s, step %d, system %c, %s%s, started in %.1f s; the mark for the next start: %s\n", model, at, here, *trial ? "on trial: " : "the usual one", trial, now(),
        mark < 0 ? "can't be read" : mark ? "STILL SET" : "off");
    keep();
    if (mark) end("FAILED: the mark must be off after every start");
    if (*trial) {
        if (at < 1 || at > last || here != todo[at - 1].to || strcmp(trial, todo[at - 1].how)) end("FAILED: not the trial that was asked for");
        say("ok     the trial runs\n");
        FILE *f = fopen("/card/TRIAL.TXT", "w");   /* so that the way back is only judged after a trial that ran */
        if (f) { fprintf(f, "%d\n", at); fclose(f); }
        keep();
        if (!strcmp(trial, "panic")) { sysctlbyname("debug.kdb.panic", NULL, NULL, &one, sizeof one); end("FAILED: no panic"); }
        if (!strcmp(trial, "hang")) { say("HANGS NOW. Take the power off and on.\n"); keep(); for (;;) pause(); }
        if (!strcmp(trial, "keep")) say("%s\n", make_usual(here) ? "ok     made the usual one" : "FAILED: can't make it the usual one");
        again();
    }
    int ran = 0;
    FILE *f = fopen("/card/TRIAL.TXT", "r");
    if (f) { fscanf(f, "%d", &ran); fclose(f); }
    if (at < 0 || at > last || here != todo[at].from) end("FAILED: the wrong system");
    if (ran != at) end("FAILED: the trial never ran");
    if (at) say("ok     after %s: the right system is back\n", todo[at - 1].what);
    if (at == last) end("ALL PASSED");
    if (!at) writing();
    step(at + 1);
    say("next: %s, in place %c\n", todo[at].what, todo[at].to);
    if (!try_once(todo[at].to, todo[at].how) || once_set() != 1) end("FAILED: can't set the mark");
    again();
}
