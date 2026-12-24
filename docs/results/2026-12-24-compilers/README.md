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

## The kernel

The same kernel built three ways: Clang 18 -O2 for any ARM, -O2 for the Pi 4, -O3 for the Pi 4. All pass the music test (runs 51550250911, 51551131394; the
second with ODE's layout and our programs built with LTO). How often the receiver gets round its loop in a second, on a Mac's own processor (HVF), taking turns:

| Round | any ARM -O2 | Pi 4 -O2 | Pi 4 -O3 |
|---|---|---|---|
| 1 | 1,908,541 | 1,882,182 | 1,898,158 |
| 2 | 1,907,050 | 1,880,027 | 1,887,339 |
| 3 (the Mac got busy) | 1,736,319 | 1,781,632 | 1,726,097 |

- No gain shown: the Pi 4 kernels were 1 % slower here. But this is Apple's processor, not the one they are tuned for. Only the Pi can tell.
- GitHub's figures (90,000 to 137,000) come from a different machine each and can't be compared.
- The user decided on Pi builds for the future: -O2 for the Pi 4, as -O3 showed no clear gain over it.

## An idea that does more than any compiler: copying in blocks

`rx_take()` copies the music sample by sample and looks at each one. With nothing missing it can copy a block in one go. `copy-in-blocks.patch`, for Lyte OS's
`rx/eta.c`, tried on a Mac with this same test: 337 to 139 ns a cycle (59 % less), every sample right, and Lyte OS's own rule tests pass. Not built in yet:
the file is shared with Lyte OS.
