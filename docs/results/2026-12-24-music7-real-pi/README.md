# music7 on the real Pi: every short test clean

Raspberry Pi 4, Schiit Eitr 2, cable, silence from the Mac's own player, sends of 0.5 ms. Kernel and programs built for the Pi 4, ODE's layout.
About 20 s counted per row (49 s for the first). [Raw](short-tests.txt), except the first row, which was read from ETA's status.

| Rate | Buffer | USB block | Gaps, late, ran dry | Last interrupts a second | Cores 0+1+2+3 | Memory |
|---|---|---|---|---|---|---|
| 44.1 kHz | 20 ms | 2 ms | 0 | 16 | 11+3+0+1 | 86.1 MB |
| 192 kHz | 20 ms | 2 ms | 0 | 25 | 17+5+0+1 | 86.2 MB |
| 192 kHz | 10 ms | 2 ms | 0 | 8 | 2+3+0+1 | 86.2 MB |
| 192 kHz | 20 ms | 0.25 ms | 0 | 7 | 2+3+0+1 | 87.6 MB |
| 192 kHz | 10 ms | 0.25 ms | 0 | 9 | 3+4+0+1 | 88.5 MB |
| 192 kHz | 20 ms | 0.125 ms | 0 | 15 | 9+3+0+1 | 89.0 MB |
| 192 kHz | 10 ms | 0.125 ms | 0 | 9 | 2+4+0+1 | 89.0 MB |

- **0.25 and 0.125 ms USB blocks work.** On music3 all 8 tries failed within a second, with "no room for sound". The cause was asking FreeBSD for
  more than its 63 transfers; `MAX_OUT` is 60 now.
- **The sound core has 1 interrupt a second and the network's core 0,** as in the emulator.
- **Interrupts were higher in the readings just after a change** (medians of 34 to 83 with the small blocks) and 7 to 15 at the end. Likely the
  restart of the stream itself, not shown.
- **Memory went from 86 to 89 MB** over the changes of block size and stayed there. music3 went from 120 to 203 MB over its failures.
- **Went wrong in the test:** the 10 ms setting didn't take in the first 0.125 ms run at 10 ms, so that run was at 20 ms (sixth line of the raw file).
  The reason isn't known. Repeated with a longer pause it took.

**Not shown:** rare gaps. The ten minutes at the safe preset were stopped after 49 s, at the user's wish for short tests. Also not tried: under
10 ms (that receiver allowed no less; [the next card does](../2026-12-24-fast-mode/README.md)), other DACs, temperature, and how much the Pi 4 build itself brings.
