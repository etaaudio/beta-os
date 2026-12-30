/* A large update is broken off and an ordinary one begun: the end of the large one's writer says nothing about the ordinary one. The receiver's rules and
 * the starter's own code (update.h), with other-test.c's stand-ins for FreeBSD. Run by rx/update-test.sh.   SPDX-License-Identifier: MIT */
#define main table_main
#include "other-test.c"
#undef main
static void keep(void) { }
static bool try_once(char place, const char *what) { (void)place; (void)what; return true; }
static int once_set(void) { return 1; }
static bool make_usual(char place) { (void)place; return true; }
#include "update.h"
#include "../rx/update.h"
#include "eta_proto.h"

static uint64_t t = 5000000000;
static update_answer say_it(uint8_t step, const uint8_t *h, uint32_t at, const uint8_t *d, size_t n)
{
    static const uint8_t me[16] = { 1 };
    uint8_t b[1500], p[4];
    update_answer a = { 0 };
    eta_ctrl_begin(b, sizeof b, ETA_T_UPDATE, 1);
    eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_UPDATE_STEP, &step, 1);
    if (h) eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_UPDATE_HEADER, h, ETA_UPD_HDR);
    if (d) {
        eta_put32(p, at); eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_UPDATE_PLACE, p, 4);
        for (size_t i = 0; i < n; i += 255) eta_ctrl_add_tlv(b, sizeof b, ETA_TAG_UPDATE_DATA, d + i, (uint8_t)(MIN(n - i, 255)));
    }
    assert(update_message(me, false, b, (size_t)eta_ctrl_finish(b), t, &a));
    return a;
}
static void writer_ends(void) { int st; assert(writer > 0 && waitpid(writer, &st, 0) == writer); update_ended(st); }
#define IS(a, st, wh) do { update_answer is = (a); if (is.state != (st) || is.why != (wh)) { printf("line %d: state %d why %d\n", __LINE__, is.state, is.why); exit(1); } } while (0)

int main(int argc, char **argv)
{
    size_t large_n, n;
    assert(argc == 4);
    uint8_t *large = all(argv[1], &large_n), *file = all(argv[2], &n);
    card_ = argv[3]; place_ = 'a'; kernel = file + ETA_UPD_HDR; kernel_n = n - ETA_UPD_HDR;
    for (int taken = 0; taken < 2; taken++) {   /* broken off before the starter looked, and with its writer at work */
        update_open(); assert(up); update_init(up); restart_at = 0;
        IS(say_it(ETA_UPD_BEGIN, large, 0, NULL, 0), ETA_UPD_RECEIVING, 0);
        if (taken) { update_step(1); assert(writer > 0); IS(say_it(ETA_UPD_PIECE, NULL, 0, large + ETA_UPD_HDR, 1000), ETA_UPD_RECEIVING, 0); }
        t += 2000000000;
        IS(say_it(ETA_UPD_BEGIN, file, 0, NULL, 0), ETA_UPD_RECEIVING, 0);
        if (taken) writer_ends(); else update_step(2);
        assert(writer < 0);
        for (uint32_t at = 0; at < kernel_n;) {
            update_answer a = say_it(ETA_UPD_PIECE, NULL, at, kernel + at, MIN(kernel_n - at, ETA_UPD_PIECE_MAX));
            IS(a, ETA_UPD_RECEIVING, 0); assert(a.place > at); at = a.place;
        }
        IS(say_it(ETA_UPD_END, file, 0, NULL, 0), ETA_UPD_WRITING, 0);
        update_step(3); writer_ends();
        IS(say_it(ETA_UPD_END, file, 0, NULL, 0), ETA_UPD_WRITTEN, 0);
    }
    /* but a writer that fails on the update that is coming in is heard */
    update_open(); update_init(up); restart_at = 0; t += 20000000000;
    IS(say_it(ETA_UPD_BEGIN, large, 0, NULL, 0), ETA_UPD_RECEIVING, 0); update_step(1);
    assert(writer > 0); kill(writer, SIGKILL); writer_ends();
    IS(say_it(ETA_UPD_END, large, 0, NULL, 0), ETA_UPD_REFUSED, ETA_UPD_EWRITE);
    puts("ok   a large update broken off, then an ordinary one: that one is written");
    free(large); free(file);
}
