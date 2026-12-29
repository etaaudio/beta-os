/* The new table's rules, on any computer: cc -o t other-test.c && ./t   SPDX-License-Identifier: MIT */
#include <assert.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static void say(const char *f, ...) { (void)f; }
static long num(const char *n) { (void)n; return 0; }
static bool set(const char *n, int v) { (void)n; (void)v; return true; }
enum { SECTOR = 512, DIOCGMEDIASIZE = 0 };
static bool overwrite(int fd, off_t at, const char *b) { (void)fd; (void)at; (void)b; return true; }
#include "other.h"
static void entry(uint8_t *e, uint8_t type, uint32_t at, uint32_t n) { e[4] = type; for (int i = 0; i < 4; i++) { e[8 + i] = (uint8_t)(at >> 8 * i); e[12 + i] = (uint8_t)(n >> 8 * i); } }
int main(void)
{
    uint8_t t[512] = { 0 }, p[512] = "ETA-OTHER-SYSTEM", was[512], x[512];
    uint64_t card = 62333952;
    (void)other_next; (void)other_noted;
    entry(t + TABLE, 0x0C, 2048, 194560); entry(t + TABLE + 16, 0xA5, 196608, 2048); t[510] = 0x55; t[511] = 0xAA; t[7] = 9;
    entry(p + 16, 0x0C, 204800, 524288); entry(p + 32, 0x0F, 729088, 0);
    memcpy(was, t, 512);
    assert(!other_table(t, p, card) && !memcmp(t, was, TABLE + 32) && le32(t + TABLE + 44) == 524288 && le32(t + TABLE + 60) == card - 729088);
    memcpy(x, t, 512); assert(!other_table(t, p, card) && !memcmp(t, x, 512));                       /* again: the same */
    memcpy(t, was, 512); assert(other_table(t, p, 729088) && !memcmp(t, was, 512));                  /* a small card */
    memcpy(x, p, 512); x[0] = 'X'; assert(other_table(t, x, card));                                  /* no plan */
    memcpy(x, p, 512); entry(x + 16, 0x0C, 4096, 524288); assert(other_table(t, x, card));           /* onto our own parts */
    memcpy(x, p, 512); entry(x + 32, 0x0F, 300000, 0); assert(other_table(t, x, card));              /* onto each other */
    entry(t + TABLE + 32, 0x83, 300000, 5000); memcpy(was, t, 512); assert(other_table(t, p, card) && !memcmp(t, was, 512));   /* somebody's part 3 */
    puts("the other system's table: ok");
}
