# Short bursts that weren't all heard

On the real Pi (βETA card, USB to S/PDIF converter, 192 kHz/24 bit, 20 ms buffer), 5 bursts of 0.6 s with 0.1 s pauses: the listener heard only some, though the card
reported 465 to 570 ms played for each, with no gaps. Cause not found yet.

- **Not muting on exact zeros.** Ten notes of 0.6 s, 0.1 s apart, in one stream: all ten heard, with exact zeros between them as well as with noise at -100 dB.
- **Not the receiver's stream rules.** `bursts.c` drives the real `lyte-os/rx/eta.c` the way `rx/main.c` does, with a pretend DAC that keeps every frame, on a Mac. 15 of 15
  bursts (5 of 2 s, 5 of 1 s, 5 of 0.6 s) reached the DAC whole and in order; the DAC was set once. The same with sends every 0.5 ms and 4 ms, up to 5 ms late, and a DAC clock
  up to 200 ppm off. With one packet dropped on purpose it says so.
- **`played_pos` proves less than it seems.** It counts every frame of the stream that has left the queue, also one the sender filled with zeros. A missing frame counts too, but shows as a gap.

Not covered: `rx/usb.c`, FreeBSD's USB, the network and the Mac's sender.

    cc -DCYC=500 -DJIT=3000 -DPPM=80 -Ilyte-os/rx docs/results/2026-12-24-short-bursts/bursts.c lyte-os/eta-protocol/common/*.c -o bursts && ./bursts

**Later the same day:** the real Pi wrote down its sounds, 9 of 9 there; see the [diary](../README.md). The test with pauses that seemed to lose notes was not valid.
