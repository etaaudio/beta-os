# Interrupts by core, with the cores used in five ways

GitHub's emulator (QEMU, run 51541473901), ETA's own sender, 48 kHz, buffer 20 ms, sends of 0.5 ms. 20 s to settle, then 40 s measured, one run each. The
length comes from the ten minutes on the real Pi: any 40 s of those had a median of 8.5 to 11 interrupts a second, the whole 9.

| Cores | Core 0 | Core 1 | Core 2 | Core 3 | All | All but USB, about | Sound |
|---|---|---|---|---|---|---|---|
| 4, one only for sound (as now) | 1012.7 | 2.5 | 2.4 | 2.5 | 1020 | 19 | whole |
| 2, one only for sound | 1011.9 | 4.9 | | | 1017 | 16 | whole |
| 4, one for sound, none ever sleeps | 1133.4 | 2.8 | 224.2 | 224.3 | 1585 | 584 | whole |
| 4, sound on any core | 1042.5 | 144.9 | 32.4 | 60.4 | 1280 | 279 | whole |
| 1 for everything | 1222.6 | | | | 1223 | 222 | **broke: 3 streams, 197 silent samples** |

- About 1001 on core 0 are USB: QEMU's DAC takes a packet a millisecond. The real Pi has 1 to 2. Not measured by itself here: 1001 is from the same
  kernel's report in the music test.
- What sets them apart is the clock: a core that is always busy, and isn't the quiet one, takes about 223 clock interrupts a second.
- "Sound on any core" also turns the quiet clock off, as that belongs to one core. "None ever sleeps": a program at idle priority on cores 0, 2 and 3.
- The emulator shows how the ways compare, not the Pi's own numbers, its heat or its timing.
