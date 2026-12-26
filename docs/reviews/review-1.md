# Code review 1

This page covers βETA OS: its kernel, its receiver, and the receiver rules it shares with [Lyte OS](https://github.com/etaaudio/lyte-os).

Read by a fresh Claude reviewer with one question: what would make it faster or safer, and would a move to C or Rust help? The reviewer only read the code. **Speeds are estimates unless it says measured**, and "open" means nobody has fixed or disproved it yet. The status was checked against `main` then.

**In short:** the device side is already C and well tuned. Expect microseconds from what is left, nothing a listener or the interrupt count would show.

| Finding | Where | Status |
|---|---|---|
| Sound was copied one frame at a time. Measured on a Mac: 337 to 139 ns per block | `lyte-os/rx/eta.c` | **Fixed** in Lyte OS, [pull request 10](https://github.com/etaaudio/lyte-os/pull/10); βETA OS gets it with its next update of that part |
| While waiting for a packet, the same stretch of sound is checked again on every turn | `lyte-os/rx/eta.c` | Open |
| After a slow change of format, the time used is from before the change, so the new stream could be ended at once | `lyte-os/rx/eta.c` | Open; found by reading, not reproduced |
| The start waits for the SD card in steps of 0.5 s; steps of 50 ms could save up to 0.45 s | `kernel/music.c` | Open; log how many tries it takes first |

**Looked at and left alone:** the packet loop, the USB queue, the build options and the update program. No fault found in the kernel patches or in `eta-update`.

**Move to C?** Nothing left to move. The shell and Python files build, test or send from another computer.

Security findings are not listed on these pages, in any ETA project; they are handled separately.
