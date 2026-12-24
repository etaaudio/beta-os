# The way to the first card with music, 2026-12-23

**In short:** the tone card's kernel worked in the emulator. The first tries with music found three faults that the tone test could not show.

| Try | Outcome |
|---|---|
| The tone card's kernel, [run 51516860011](https://github.com/etaaudio/beta-os/actions/runs/51516860011) | Clean in all five ways, and clean again after the DAC was unplugged for 3 and 30 s. **GitHub called it failed, wrongly:** our check took "FAIL nothing came back", the message we want when the plug is out, for a fault. The run with FreeBSD's fault checks was clean too and was called failed for the same reason. The kernel holds about 1.5 MB more after each unplug, in both; not looked into yet |
| The same kernel on an emulated Pi 4 | It printed nothing. That says nothing either way: the real card starts through FreeBSD's own loader |
| The new receiver on standard FreeBSD, emulated on a Mac | 10 s of a test signal from a stand-in sender: by the receiver's own counts no gap, nothing late. The sound itself wasn't compared here |
| The sender stands still for a second | **Fault 1: USB froze for 2.0 s, up to four times in a row.** FreeBSD ties a transfer to a time slot when little is queued. When it comes too late for it, the emulated chip waits until its counter comes round, 2.048 s later. Every freeze we recorded began at such a transfer |
| The DAC pulled out | **Fault 2:** asking a DAC that has just gone takes FreeBSD 5 s, and our first program stopped the receiver after 5 s. The pairing was lost, the music came back |

**What we changed**
- Our kernel starts sound "as soon as possible", never at a fixed slot. Not run yet when this was written.
- The receiver takes the DAC anew if nothing comes back for 0.25 s. On standard FreeBSD this ended the freezes within a second.
- The first program waits 12 s before it calls the receiver stuck.

**Fault 3, from reading the code:** after one damaged packet, FreeBSD's driver for the Pi's network port stays at that packet for good. Mended in
`kernel/0003`; the emulator has no such port, so only a Pi can show it.

## A fresh review of the code, before the first real test

Six more faults, which the emulator with its always well-behaved DAC had not shown. All are mended:
1. The watchdog would never have started on a real Pi: FreeBSD turns 10 s into 17 s, and the Pi's can do 15 s at most. It is 8 s now.
2. Without a cleanly playing DAC, the card never counted our kernel as working and never saved its messages.
3. "USB has stopped" could not notice a stopped USB chip, and could restart the Pi when somebody's own USB hub was switched off. It now asks the Pi 4's own hub.
4. That question could take longer than the watchdog waits. It is asked by a separate program now.
5. Lost USB packets were reported as good sound. They count as bad now.
6. A DAC that doesn't answer got the receiver stopped, without a reason.

Also: the card asks for the Pi's full speed, as our kernel can't change it.

Tried after that on standard FreeBSD, emulated on a Mac: DAC out for 13 s. The receiver kept running, and played again 1 s after it found the DAC.
Faults 1, 3 and 4 can only be shown on a real Pi.
