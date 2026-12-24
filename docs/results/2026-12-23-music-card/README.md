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
