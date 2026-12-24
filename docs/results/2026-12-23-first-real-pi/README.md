# The first real Pi, 2026-12-23

**In short:** βETA OS's receiver plays real ETA music on a real Pi 4 with a real DAC. This was standard FreeBSD 15.1, not our small kernel.

Card `beta-os-music0`, Pi 4, Schiit Eitr 2 (USB Audio 2), 44.1 kHz/16 bit, buffer 20 ms, sends of 0.5 ms. The Mac sent **over Wi-Fi**, not over a direct cable.

| | Seen |
|---|---|
| Pairing, finding the DAC | by itself |
| Buffer | 18.6 to 22.7 ms |
| Ran dry | 0 times |
| Gaps | up to 4 in one stream, within the first minutes; 0 in the last half minute watched. Wi-Fi is the likely cause, not shown |
| Interrupts a second | **31,600 to 33,000** |
| of these | Pi's PCI chip 8,000 and the USB chip behind it 8,000 (the same ones, counted twice), network 3,600 to 4,000, clock about 3,600 |
| Memory | 135 MB, 16 programs |

Watched for about two minutes. Whether it sounded right is the listener's to say: "it seems to be working to me".

**What it tells us:** standard FreeBSD takes one USB interrupt for each 1/8000 s. That is what our kernel's first change removes, and the network's groups the
other part. Neither has run on a real Pi yet.

## The small kernel's first music test on GitHub: failed

[Run 51519723336](https://github.com/etaaudio/beta-os/actions/runs/51519723336): "panic: watchdog timeout" after 17 s, before any music, in both versions. The first
program was running and feeding the timer, but with WDIOC_PATPAT: FreeBSD 15.1 has that in its header only, and its kernel answers with an error, which we
did not look at. WDIOC_SETTIMEOUT feeds it as well. On a real Pi this would have been a restart every few seconds.

## Our own small kernel on the real Pi: it plays, with 164 interrupts a second

The same evening, Pi, DAC and settings, over a cable, card `beta-os-music2` (9 MB; starts through FreeBSD's loader, no other FreeBSD on it):

| | Standard FreeBSD | Our small kernel |
|---|---|---|
| Interrupts a second | 33,000 | **164 to 187** |
| of these, network | 4,000 | 152 |
| of these, USB | 8,000, counted twice | 0 to 18, counted twice |
| of these, clock | 3,600 (over Wi-Fi) | 4 to 5 |
| Memory, programs | 135 MB, 16 | 88 MB, 2 |
| Started in | not noted | 4.7 s, by the kernel's own clock |
| Gaps, late, ran dry | 0, 0, 0 (half a minute) | 0, 0, 0 (40 s) |
| Buffer | 17 to 20 ms | 20.1 to 23.1 ms, and one reading of 44.7 ms, not explained |

So the VL805 USB chip does honour the "no interrupt" mark, which no emulator could tell. Watched for 40 s only; 10 minutes, unplugging and other formats come next.

**The card before it, `beta-os-music1`, was silent, by our own mistake:** FreeBSD leaves IPv6 off on a new port until a program turns it on. The standard
one's start-up scripts do that, our first program did not. The tests on GitHub had shown it ("address unreachable"), hidden behind the watchdog's panic.

This kernel was GitHub's from commit b38b762, with our two programs replaced on the Mac by ones with both faults mended.

## 10 minutes at the safe preset, our small kernel: nothing missing

20 ms buffer, 0.5 ms sends, 44.1 kHz/16 bit, over the cable, real music. 396 readings (`small-kernel-10-minutes.csv`: time, state, receiver, rate, format, send
in µs, buffer, level, ppm, interrupts, memory, stream, then the receiver's gaps, late, dry and the sender's gaps, dry, dropped).

- Gaps 0, late 0, ran dry 0, dropped 0. The music was stopped and started once, after 8 minutes.
- Interrupts a second: 161 to 173, 164 on average.
- Buffer level 20.1 ms on average, 15.4 to 40.9. Eleven single readings were over 26 ms. Not explained; no sound was lost by them.
- **Memory went from 88.0 to 96.3 MB,** 7.8 of it when the music was started again. If every start takes that much, it will run out one day. To be tested.

## Unplugging the DAC on the real Pi, our small kernel: the music came back both times, without a restart

Same evening, same settings, seen from ETA on the Mac:

| | Short | Long |
|---|---|---|
| DAC lost, stream ended | 22:28:05 | 22:28:20 |
| Music again | 22:28:15 | 22:29:05 |
| Interrupts a second meanwhile | not seen | 40 to 50 |
| Gaps, late, dry afterwards | 0 | 0 |

The times hold the time the plug was out, which was not clocked. The owner: "it didn't reboot like lyte". Lyte OS's newer repairs have not been on a Pi yet.

Memory: 96.3 MB before, 98.1 MB after two new streams. So a start does not take 8 MB each time, but it still grows.

**One gap** with 15 late packets at 22:27:04, in the stream before that, while the listener paused and played ten times. Those pauses did not reach the Pi:
the player went on with silence. Whether Mac, cable or Pi was late isn't known.
