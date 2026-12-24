# The sound core empties the network port; USB's blocks change size while music plays

**Later, 2026-12-24:** blocks of 0.25 and 0.125 ms work, memory stays at 86 to 89 MB, and sends of 0.125 ms are taken ([small blocks](../2026-12-24-music7-real-pi/README.md),
[fast mode](../2026-12-24-fast-mode/README.md)). What follows is what we knew the day before.

Code: patch 0004, `rx/net.c`, `rx/usb.c`; card `beta-os-music3`, kernel from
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

## On the real Pi 4 (Schiit Eitr 2, 44.1 kHz/16 bit, 20 ms buffer, a podcast)

| | Before (`beta-os-music2`), cable | Cable | Wi-Fi |
|---|---|---|---|
| Interrupts a second, 0.5 ms sends | 161 to 173 | **8 to 10** | 9 to 18 |
| Interrupts a second, 4 ms sends | 135 | **8 to 11** | 8 to 17 |
| Gaps | 0 in 10 minutes | 0 in three checks of about 35 s | about 18 in 2.5 minutes |

- About 50 a second in a reading that has a stream's or the DAC's start in it. Memory 90.1 MB, 93.6 after some restarts.
- Over Wi-Fi the gaps came in bursts of late packets; on the cable none. Same card, same minutes: so the Wi-Fi, most likely. The first card had gaps over Wi-Fi too.
- Our mistake: two sessions changed settings at once during the cable check at 0.5 ms (send cycle, USB block), so the stream restarted in it and part of it
  may not have run at the settings named.

- **Ten minutes in a row** on the cable, 20 ms buffer, **4 ms** sends, one stream, 589 readings (`ten-minutes.csv`): 0 gaps, 0 late, 0 dry, nothing lost on the Mac;
  7 to 52 interrupts a second, 9.8 on average; memory 119.9 to 120.2 MB; level 17.9 to 34.4 ms, one reading above 30. Meant for 0.5 ms sends: another
  test put the setting back to 4 ms as this one started. Ten minutes at 0.5 ms are still to do.

**USB blocks**, 20 ms buffer, 0.5 ms sends, 5 s to settle and 30 s measured, changed while music played:

| Block | Transfers | Gaps, dry | Level, ms | Interrupts a second |
|---|---|---|---|---|
| 2 ms (automatic) | 16 | 0 | 20.2 to 20.6 | 8 |
| 1 ms | 16 | 0 | 19.8 to 24.8 | 10 |
| 0.5 ms | 32 | 0 | 19.6 to 24.6 | 9 |
| 0.25 ms | 64 | **failed** | | |
| 0.125 ms | 120 | **failed** | | |

No gain from smaller blocks. A first run (`usb-blocks.txt`) had our other test's settings mixed in: its figures don't count, and its clean counters for
0.25 and 0.125 ms were those of the stream after the restart.

**Why 0.25 and 0.125 ms failed** (24 December, `small-blocks.txt`): both sizes failed within a second in each of four combinations (20 ms buffer with 0.5 and
4 ms sends, 300 ms with 4 ms, 10 ms with 0.5 ms), always with "no room for sound (12)". FreeBSD allows 63 transfers on one endpoint (`USB_EP_REF_MAX`,
`sys/dev/usb/usbdi.h`), we asked for 64 and 120. So the size itself was not the trouble, our count was. The receiver now takes 60 at most: 15 ms queued with
blocks of 0.25 ms, 7.5 ms with 0.125 ms. Not yet tried on the Pi, and QEMU's DAC can't take blocks under 1 ms. Each failed start also kept memory (120 to 175 MB
in these eight tests), which patch 0005 is meant to end.

**0.5 ms blocks with the other hard settings**, 192 kHz, cable, 5 s to settle and 20 s measured each, silence:

| Block | Buffer | Sends | Gaps, late, dry | Level, ms | Interrupts a second |
|---|---|---|---|---|---|
| 0.5 ms | 20 ms | 0.5 ms | 0 | 19.7 to 20.2 | 10 |
| 0.5 ms | 10 ms | 0.5 ms | 0 | 9.9 to 11.2 | 9 |
| 0.5 ms | 10 ms | 0.25 ms | 0 | 9.8 to 12.8 | 10 |
| 2 ms | 10 ms | 0.5 ms | 0 | 9.4 to 13.5 | 9 |

Sends of 0.125 ms were asked for too, but ETA used 0.5 ms: the receiver takes 0.125 only in fast mode, with a buffer under 10 ms.

## Memory: every start of the DAC took 48 pages for good

90 MB grew to 117.5 MB with the tests above. In the test FreeBSD (its own standard kernel, `usbtest/restart.c`): 0.19 MB a start, in a straight line, and
`hw.busdma.total_bpages` 4110, 4622, 5134 after 0, 11 and 22 starts, which is all of it. FreeBSD on arm64 reserves "bounce" pages for every DMA tag and USB makes
new tags for every transfer; the pages are never given back, nor used for the next tag. The limit of 4,096 pages doesn't hold for new tags.
Patch 0005 hands them on. Not yet run anywhere when this was written.

## What the emulator could not show

**Only the Pi can:** its own network port (above), blocks under 1 ms (QEMU's DAC takes a packet a ms; not tried yet), and interrupts in total (above). Not tried anywhere: the receiver hanging, after which the driver gives the interrupts back within a second.

Failed on the way:
- Run 51530978085: a missing declaration in the emulator's network driver; nothing was built.
- Runs 51527725816 and 51532191412 are red although the music passed: the test read the results with mtools, which refuses a card that was never unmounted
  ("Error reading FAT"). It now mounts it, which works (run 51534398074, music clean again; red only because `xz` warned about the owner of the recordings).
- Run 51527725816, fault-checking kernel: FreeBSD asked for its root instead of taking it, once. Cause unknown. The root's name is now fixed in the kernel; the card's loader names it too.
