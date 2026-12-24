# Compilers and their levels

## ETA's sound rules

`compilers/run.sh` on GitHub's real ARM machines (run 51550400725): one send cycle in and out, 192 kHz, 32 bit, 0.5 ms. 200,000 cycles a try, the middle of 11
tries, taking turns. Every sample was right in all of them. "Pi 4": `-mcpu=cortex-a72+nocrypto`, as the Pi 4's chip has no crypto instructions.

| Built with | ns a cycle, Neoverse N2 | Neoverse V3 |
|---|---|---|
| Clang 18 -O2 (what we had) | 530 | 510 |
| Clang 18 -O2, Pi 4 | 529 | 509 |
| Clang 18 -O3, Pi 4 | 530 | 510 |
| Clang 18 -Os, Pi 4 | 534 | 513 |
| **Clang 18 -O2, Pi 4, as one piece (LTO)** | **463** | **468** |
| Clang 18 -O3, Pi 4, LTO | 513 | 500 |
| Clang 20 -O2, Pi 4 | 529 | 510 |
| Clang 20 -O3, Pi 4, LTO | 527 | 508 |
| GCC 14 -O2, Pi 4 | 553 | 539 |
| GCC 14 -O3, Pi 4 | 550 | 537 |
| GCC 14 -O2, Pi 4, LTO | 590 | 543 |
| GCC 14 -O3, Pi 4, LTO | 590 | 542 |

- The best takes 8 to 13 % less time. But the whole job is about 0.5 microseconds in every 500: 0.1 % of one core. Nothing to hear, and no fewer interrupts.
- Part of LTO's gain may be the test's own loop melted into the rules; the receiver's loop is another one.
- Not a Pi's processor. Clang 20 -O2 with LTO was not among them.
