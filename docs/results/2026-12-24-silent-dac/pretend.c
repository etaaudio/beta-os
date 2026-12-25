/* SPDX-License-Identifier: MIT */
/* rx/main.c with a pretend clock and a pretend DAC: MODE 0 none, 1 plugged in but silent, 2 silent and each search takes 5 s, 3 a good DAC */
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
static ssize_t w(int,const void*,size_t);
#include <unistd.h>
#include <poll.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define write w
#define poll(...) 0
#define main receiver
#include MAINC
#undef main
#undef write
#undef poll
static uint64_t T=1000000000, last, worst, started; static int beats, on; static usb_stats st; const char *net_if; bool usb_emulator;
uint64_t now_ns(void){ return T; }
static void done(void){ if (T-last>worst) worst=T-last; printf("RESULT mode %d: %d signs of life in 60 s, longest silence %.2f s, %s\n", MODE, beats, worst/1e9, worst>12e9?"WOULD BE STOPPED (12 s)":"fine"); exit(0); }
static ssize_t w(int fd,const void*b,size_t n){ (void)fd;(void)b; if(T-last>worst&&last)worst=T-last; last=T; beats++; return (ssize_t)n; }
bool net_open(uint32_t*m){ *m=1500; last=T; return true; } bool net_next(uint8_t*b,size_t c,size_t*n,rx_addr*a){ (void)b;(void)c;(void)n;(void)a; T+=100000; if(T>61000000000ull) done(); return false; }
bool net_cable(void){return true;} void net_wait(int ms){ T+=ms*1000000ull/10; }
bool usb_open(void){ if(MODE==2) T+=5000000000ull; return MODE>0; } bool usb_start(uint8_t b,uint32_t r){ (void)b;(void)r; started=T; on=1; return true; }
bool usb_collect(void){ if(MODE==3){ uint64_t e=T-started; st.frames=e*44100/1000000000; st.feedback++; return true;} return T-started<250000000; } void usb_close(void){on=0;}
const char*usb_why(void){return "nothing came back";} const char*usb_name(void){return "x";} const usb_stats*usb_count(void){return &st;}
unsigned usb_formats(usb_format*f,unsigned n){ (void)n; f[0]=(usb_format){2,44100}; return 1; } unsigned usb_least(void){return 125;} void usb_block(unsigned u){(void)u;}
uint8_t*usb_piece(uint32_t*k){(void)k;return NULL;} bool usb_send(void){return true;} int64_t usb_left_ns(void){return 1;}
void rx_init(const char*n,unsigned b,const uint8_t*i,uint16_t e,uint32_t m){(void)n;(void)b;(void)i;(void)e;(void)m;} void rx_fast(unsigned b){(void)b;} void rx_blocks(unsigned l){(void)l;} unsigned rx_block(void){return 2000;}
void rx_dac(const char*n,const rx_format*f,unsigned c){(void)n;(void)f;(void)c;} void rx_numbers(const char*t){(void)t;} void rx_cable_out(void){}
void rx_packet(const uint8_t*b,size_t n,const rx_addr*a,uint64_t t){(void)b;(void)n;(void)a;(void)t;} bool rx_take(uint8_t*b,uint32_t f,int64_t l){(void)b;(void)f;(void)l;return false;} void rx_tick(uint64_t n,int64_t l,unsigned d){(void)n;(void)l;(void)d;}
int procctl(int a,int b,int c,void*d){(void)a;(void)b;(void)c;(void)d;return 0;} int setresgid(gid_t a,gid_t b,gid_t c){(void)a;(void)b;(void)c;return 0;} int setresuid(uid_t a,uid_t b,uid_t c){(void)a;(void)b;(void)c;return 0;}
#define setuid(x) -1
ssize_t getrandom(void*b,size_t n,unsigned f){(void)f;memset(b,1,n);return (ssize_t)n;}
int main(void){ char*a[]={"r","p","n","20",0}; return receiver(4,a); }
