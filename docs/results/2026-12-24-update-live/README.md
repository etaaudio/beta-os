# The first update over the network on a real Pi 4

2026-12-24, βETA OS 1.2.0-beta.1 on the card, 1.2.0-beta.2 sent from a Mac over Wi-Fi with `kernel/update-send.py`. The log: [log.txt](log.txt).

| Step | Result |
|---|---|
| While music plays | refused as busy; the music went on |
| Sending 9,183,160 bytes | 7,203 pieces, 26.6 s |
| Writing to the card, and reading it back from the card itself | 5.1 s |
| Starting again until the new version answered | 25 s, of which 3 s are waiting on purpose |
| The DAC in the new version | found |
| Keeping it | 1.0 s |

The power was then switched off and on: it started 1.2.0-beta.2 again.

**Not tested here:** sending over the network cable, a power cut during the writing, going back because nobody keeps the new system, another card or DAC.

**What went wrong before:** the first build ignored every update, since eta-protocol's reader drops kinds of message it doesn't know. A pretend Pi on the Mac showed it. In
the emulator the SD card gets stuck on 512 KB written at once ("Controller never released inhibit bit"); the real Pi doesn't.
