/* The rules for another system that comes with an update, on any computer:   cc -Ieta-update/common -Ieta-update/third_party/sha-2 other-test.c sha-256.c -o t
 *   ./t   the table alone;   ./t <with-other.py's file> <its kernel> <a card, gets written to>   all of it;   and behind those three, for trial-test.sh:
 *   bring | bring-half | bring-start (it stops within our kernel, before ODE) | start | switch | switch-cut (the power goes) | look <the place that runs> [trial]   one step of it   SPDX-License-Identifier: MIT */
#include <sys/ioctl.h>
#include <assert.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "sha-256.h"
#include "../rx/update_shared.h"
#undef __aligned
#define __aligned(n) __attribute__((aligned(n)))
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
static void say(const char *f, ...) { (void)f; }
static long num(const char *n) { (void)n; return 0; }
static bool set(const char *n, int v) { (void)n; (void)v; return true; }
static double now(void) { return 0; }
static char place_ = 'b';
static char running_place(void) { return place_; }
enum { SECTOR = 512, DIOCGMEDIASIZE = 0, STEP = 65536 };
#define ioctl(fd, what, to) (*(to) = lseek(fd, 0, SEEK_END), what)
static const char *card_;
#define WHOLE_CARD card_
typedef struct { struct Sha_256 s; uint8_t is[32]; } SHA256_CTX;   /* FreeBSD's names */
static void SHA256_Init(SHA256_CTX *c) { sha_256_init(&c->s, c->is); }
static void SHA256_Update(SHA256_CTX *c, const void *b, size_t n) { sha_256_write(&c->s, b, n); }
static void SHA256_Final(uint8_t *to, SHA256_CTX *c) { sha_256_close(&c->s); memcpy(to, c->is, 32); }
static int fuse = -1;   /* the power goes at this write of a single sector */
static bool overwrite(int fd, off_t at, const char *b) { return fuse-- != 0 && pwrite(fd, b, SECTOR, at) == SECTOR; }
static uint8_t *kernel; static size_t kernel_n; static int placed;
static const char *write_place(char place, const uint8_t *k, size_t n, const uint8_t want[32])
{
    uint8_t is[32]; calc_sha_256(is, k, n);
    assert(place == 'b' && n == kernel_n && !memcmp(k, kernel, n) && !memcmp(is, want, 32)); placed++;
    return NULL;
}
#include "other.h"
static void entry(uint8_t *e, uint8_t type, uint32_t at, uint32_t n) { e[4] = type; for (int i = 0; i < 4; i++) { e[8 + i] = (uint8_t)(at >> 8 * i); e[12 + i] = (uint8_t)(n >> 8 * i); } }
static uint8_t *all(const char *name, size_t *n) { FILE *f = fopen(name, "rb"); assert(f); fseek(f, 0, SEEK_END); *n = (size_t)ftell(f); rewind(f); uint8_t *b = malloc(*n); assert(b && fread(b, 1, *n, f) == *n); fclose(f); return b; }
struct from { const uint8_t *b; size_t at, n; };
static bool more(void *v, uint8_t *to, size_t n) { struct from *f = v; if (f->n - f->at < n) return false; memcpy(to, f->b + f->at, n); f->at += n; return true; }
static int step(char **a)   /* the file, its kernel, the card, what, and for `look` the place and whether it is on trial */
{
    size_t n; uint8_t *f = all(a[0], &n), want[32]; kernel = all(a[1], &kernel_n); card_ = a[2];
    const char *what = a[3], *why = NULL; uint32_t code; off_t size = 0;
    if (!strcmp(what, "look")) {
        place_ = *a[4]; other_look(a[5]);
        printf("%s%s%s\n", other_failed ? "no way back" : "nothing", other_waiting ? ", waits" : "", other_ready ? ", can start" : "");
    } else if (!strcmp(what, "start")) why = other_next();
    else if (!strcmp(what, "switch")) why = other_asked();
    else if (!strcmp(what, "switch-cut")) { fuse = 0; why = other_asked(); }
    else {
        int fd = whole_card(&size); assert(fd >= 0); calc_sha_256(want, f, n);
        why = other_write(fd, (uint64_t)size / SECTOR, more, &(struct from){ f, 0, !strcmp(what, "bring") ? n : !strcmp(what, "bring-half") ? n / 2 : FRONT + 512 }, n, want, 'b', &code);
    }
    if (why) puts(why);
    return !!why;
}
int main(int argc, char **argv)
{
    if (argc > 4) return step(argv + 1);
    uint8_t t[512] = { 0 }, p[512] = "ETA-OTHER-SYSTEM", was[512], x[512];
    uint64_t card = 62333952;
    (void)other_take;
    entry(t + TABLE, 0x0C, 2048, 194560); entry(t + TABLE + 16, 0xA5, 196608, 2048); t[510] = 0x55; t[511] = 0xAA; t[7] = 9;
    entry(p + 16, 0x0C, 204800, 524288); entry(p + 32, 0x0F, 729088, 0);
    memcpy(was, t, 512);
    assert(!other_table(t, p + 16, card) && !memcmp(t, was, TABLE + 32) && le32(t + TABLE + 44) == 524288 && le32(t + TABLE + 60) == card - 729088);
    memcpy(x, t, 512); assert(!other_table(t, p + 16, card) && !memcmp(t, x, 512));                       /* again: the same */
    memcpy(t, was, 512); assert(other_table(t, p + 16, 729088) && !memcmp(t, was, 512));                  /* a small card */
    memcpy(x, p, 512); entry(x + 16, 0x0C, 4096, 524288); assert(other_table(t, x + 16, card));           /* onto our own parts */
    memcpy(x, p, 512); entry(x + 32, 0x0F, 300000, 0); assert(other_table(t, x + 16, card));              /* onto each other */
    entry(t + TABLE + 32, 0x83, 300000, 5000); memcpy(was, t, 512); assert(other_table(t, p + 16, card) && !memcmp(t, was, 512));   /* somebody's part 3 */
    puts("the other system's table: ok");
    if (argc < 4) return 0;

    size_t n; uint8_t *f = all(argv[1], &n), want[32], bad[32] = { 0 }; kernel = all(argv[2], &kernel_n);
    int fd = open(argv[3], O_RDWR); assert(fd >= 0);
    uint64_t size = (uint64_t)lseek(fd, 0, SEEK_END) / SECTOR; uint32_t code = 0;
    calc_sha_256(want, f, n);
    assert(pread(fd, was, 512, 0) == 512);
#define TRY(sz, sum, len) other_write(fd, sz, more, &(struct from){ f, 0, len }, n, sum, 'b', &code)
#define UNTOUCHED() (pread(fd, x, 512, 0) == 512 && !memcmp(x, was, 512) && !other_plan(fd, (char *)x))
    assert(TRY(300000, want, n) && code == ETA_UPD_ESIZE && UNTOUCHED());             /* a small card */
    code = 0; assert(TRY(size, want, n - 1) && code == ETA_UPD_ENOTBEGUN && UNTOUCHED());   /* the last byte never comes */
    code = 0; assert(TRY(size, bad, n) && code == ETA_UPD_EDATA && UNTOUCHED() && !placed);   /* not what was signed */
    for (int i = 0; i < 2; i++) {                                                     /* the power goes: before the plan, before the table */
        fuse = i; assert(TRY(size, want, n)); assert(pread(fd, x, 512, 0) == 512 && !memcmp(x, was, 512)); assert(other_plan(fd, (char *)x) == (i == 1));
    }
    fuse = -1; assert(!TRY(size, want, n) && placed == 3);
    assert(other_plan(fd, (char *)x) && x[PLAN_WAITS] == 'b');
    assert(pread(fd, x, 512, 0) == 512 && !memcmp(x, was, TABLE + 32) && x[TABLE + 32 + 4] == 0x0C && x[TABLE + 48 + 4] == 0x0F);
    assert(!TRY(size, want, n) && placed == 4);                                       /* once more, onto itself */
    puts("all of it written: ok");
}
