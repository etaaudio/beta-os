# Try a system once, and go back: proof 1 of the update design

Card: `kernel/make-two-places.sh` with the kernel of commit 9193766. Two places for the system, each a file of 16 MB, larger than the system in it.

| Step | Emulator (GitHub) | Real Pi 4 |
|---|---|---|
| A good system that nobody keeps: the old one comes back | passed | passed |
| A system that panics: the old one comes back | passed | passed |
| A good system that is kept: it becomes the usual one | passed | passed |
| A system that hangs, then the power goes: the old one comes back | passed | the trial ran and hung as meant; the start after the power cut isn't on the card yet |

On the Pi each start took 1.9 to 2.0 s by the kernel's clock, and the mark for "once" was off at every start, also during the hang: `pi4-until-the-hang.txt`.
Not tried: a power cut while the mark is being written, and the watchdog ending a hang by itself (this card doesn't use it).

Our own mistakes on the way: headers in the wrong order; 1 MB read in one go, which QEMU 8.2's SD card doesn't survive. QEMU 11.2 on a Mac stopped before it found
the SD card, twice, so only GitHub's older QEMU ran it.
