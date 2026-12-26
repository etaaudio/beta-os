# A DAC that is plugged in but silent

**The fault:** found by reading the code. The receiver told the first program "I am alive" only on every tenth *failed* search for a DAC. A DAC that is found and started, but never
takes any sound, is no failed search. So after 12 s the first program stopped the receiver, again and again, and each time the paired senders were forgotten.

**The fix** (`rx/main.c`): without a DAC it reports by the clock, once a second.

**Shown with a pretend DAC and a pretend clock** ([program](pretend.c)), 60 s each, on a Mac. The limit is 12 s:

| | Longest silence before | Now |
|---|---|---|
| No DAC | 1.0 s | 1.0 s |
| DAC silent | **60 s, all of it** | 1.0 s |
| DAC silent, each search takes 5 s | **all of it** | 5.8 s |
| DAC plays | 1.0 s | 1.0 s |

Not shown: a real DAC that does this. QEMU has none. The first 1.1.0 pre-release card (checksum 8236a65d) still has the fault.
To run it: two headers FreeBSD has and a Mac hasn't (`sys/procctl.h`, `sys/random.h`) were stood in for, and the lines that give up the program's rights were taken out.
