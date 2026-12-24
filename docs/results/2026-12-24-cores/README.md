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

## Again, and ODE's layout

The five once more (run 51544161433), all but USB: 20, 16, 541, 247 and 223, in the order above. Sound whole in the same four, broken again with one core.

ODE's Pure mode gives core 0 to USB and the system, core 1 to every other program, core 2 to the network's interrupts and core 3 to sound alone
(`layout=ode`: also keeps the kernel's own threads that belong to no core off 2 and 3). Run 51545672210, one run each, same measuring, USB now counted by name:

| Layout | Core 0 without USB | Core 1 | Core 2 | Core 3 | All but USB | Sound core | Sound |
|---|---|---|---|---|---|---|---|
| today: sound on core 1 | 15.5 | 2.4 | 2.9 | 2.7 | 23.5 | 2.4 | whole |
| ODE's, network interrupts on core 2 | 24.4 | 7.1 | 2024.1 | 0.8 | 2056 | 0.8 | whole |
| ODE's, the sound core collects | 7.8 | 5.3 | 0.0 | 0.9 | **14.0** | **0.9** | whole |

- The network costs about 2,000 interrupts a second when it isn't collected, a packet each 0.5 ms. On the Pi our 8 ms groups would make that far fewer; QEMU's
  port has no such groups. The log lists them under core 0 by name; the count by core has them on core 2.
- FreeBSD could pin everything asked for: 3 network interrupts and 39 kernel threads were moved.
- Core 0 varies by itself between runs (clock 6 to 21), so 23.5 against 14.0 is mostly that. The sound core's 2.4 against 0.9 is steadier.
- Core 2 has nothing to do once the sound core collects.
- Not shown here: the Pi's own network port and USB, its timing, its heat.

After this the user decided: the network is always collected. The switches for that, for collecting USB, for the quiet clock and for the groups are gone.

## Once more: the totals are the same, the sound core is not

Run 51548707182:

| Layout | Core 0 without USB | Core 1 | Core 2 | Core 3 | All but USB | Sound core | Sound |
|---|---|---|---|---|---|---|---|
| sound on core 1 (30 s) | 8.4 | 2.1 | 2.9 | 2.4 | 15.8 | 2.1 | whole |
| ODE's, collecting | 8.8 | 6.1 | 0.0 | 1.0 | 15.9 | 1.0 | whole |

- So the earlier 23.5 against 14.0 was chance, as suspected: in all, both layouts make about the same. What ODE's does is move the small work off the sound
  core (0.9 and 1.0 against 2.1 to 2.5) and leave core 2 with none.
- The first row's job failed: the last of its four counts came after the emulator had closed. Read by hand from the three it had. The test is 10 s longer now.
- ODE's layout is the default from here on, for the sound core's sake; `layout=beta` goes back.
