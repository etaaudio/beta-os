# The sound core empties the network port; USB's blocks change size while music plays

Emulator only so far. Code: patch 0004, `rx/net.c`, `rx/usb.c`; card `beta-os-music3`, kernel from
[run 51532191412](https://github.com/etaaudio/beta-os/actions/runs/51532191412) (2f5b02a).

| With ETA's real sender, 0.5 ms sends | Small kernel | Fault-checking kernel |
|---|---|---|
| A minute at 20 ms | exact | exact |
| DAC out 3 s, 30 s | exact, came back | exact, came back |
| Sender stands still for a second | exact | exact |
| USB blocks 2 ms, 1 ms, 0.125 ms (refused, as it should be), automatic, while it plays | exact, a break at each change | the same |
| Buffer to 300 ms | exact | exact |
| Network port's interrupts a second | about 2,000 before, not among the three largest now (under 2) | the same |

"Exact": every sample there and in its place, to within a rounding step, as QEMU's DAC plays at 240/255 of full volume.

**Not shown here, only the Pi can:** its own network port's part of patch 0004, blocks under 1 ms (QEMU's DAC takes a packet a ms), and
interrupts in total. Not tried anywhere: the receiver hanging, after which the driver gives the interrupts back within a second.

Failed on the way:
- Run 51530978085: a missing declaration in the emulator's network driver; nothing was built.
- Runs 51527725816 and 51532191412 are red although the music passed: the test read the results with mtools, which refuses a card that was never unmounted
  ("Error reading FAT"). It now mounts it. The corrected reading has not run yet.
- Run 51527725816, fault-checking kernel: FreeBSD asked for its root instead of taking it, once. Cause unknown. The root's name is now fixed in the kernel; the card's loader names it too.
- Memory still grows with each new stream and each replug.
