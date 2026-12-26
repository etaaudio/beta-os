/* first program of the comparison: what rc.local does on the BETA OS card, on Lyte OS's kernel, sound on core 1 as Lyte OS does */
#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/wait.h>
#include <unistd.h>
int main(void)
{
    mount("proc", "/proc", "proc", 0, NULL); mount("dev", "/dev", "devtmpfs", 0, NULL); mount("sys", "/sys", "sysfs", 0, NULL);
    sleep(5);
    static char *sets[][9] = { {"p","-e","-t","-n","5","-s","10"}, {"p","-e","-s","10"}, {"p","-e","-w","-s","10"}, {"p","-e","-m","8","-s","10"}, {"p","-e","-m","16","-n","2","-s"}, {"p","-e","-m","1","-n","16","-s","10"} };
    sets[4][7] = "10";
    for (int i = 0; i < 6; i++) {
        printf("=="); for (int k = 2; sets[i][k]; k++) printf(" %s", sets[i][k]); printf("\n"); fflush(stdout);
        pid_t p = fork();
        if (!p) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(1, &s); if (sched_setaffinity(0, sizeof s, &s)) printf("NOT PINNED\n"); execv("/play", sets[i]); printf("no program\n"); _exit(1); }
        int st; waitpid(p, &st, 0);
    }
    printf("THE END\n"); fflush(stdout); sleep(1); reboot(RB_POWER_OFF);
    for (;;) pause();
}
