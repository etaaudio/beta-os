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
