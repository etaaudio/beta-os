A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name. **This is a test version.** The normal version is still [1.2.2](https://github.com/etaaudio/beta-os/releases/tag/v1.2.2).

**New in 1.2.4-beta.1: the Pi's green light tells you how it is doing**

| Green light | Meaning |
|---|---|
| Steady | It works, and the DAC is taking sound |
| Fast blinking | Still starting, a check failed, or no working DAC |
| Off, or slow repeating flashes | It didn't start |

It also blinks for about 2 seconds when music starts or the USB cycle changes, because the DAC starts again then. It won't sound different.

**Nobody has seen the light on a real Pi yet.** The emulator has no light: there we could only check when it should blink and when not. If the light doesn't work, the music should play as before.

**Please check on your Pi**
1. The green light blinks fast while it starts, then stays on with the DAC connected and switched on.
2. Pull the DAC: it blinks. Plug it in again: it stays on again.
3. Start without a DAC: it keeps blinking.
4. The red light stays as it was.
5. While music plays, press `o` in `eta-tui`: about 5 to 9 interrupts a second.

**Not explained yet:** in the emulator, one processor core's clock now and then runs at 30 to 60 a second instead of 5 to 20. We saw it in two runs on a Mac and one on GitHub with this version, and with older versions too. The music had no gaps from it on GitHub. If point 5 shows much more than 9, please tell us.

**Also in it, from 1.2.3:** it can store whole songs that a coming version of ETA Player sends ahead. That hasn't run on a real Pi yet either.

**Put it on a card**
1. Download `beta-os-1.2.4-beta.1-card.img.xz` (7 MB). The `.update` file isn't needed for this.
2. Use a **spare** SD card of 128 MB or more, not your ODE or Lyte OS card: everything on it is erased.
3. In Raspberry Pi Imager choose **Use custom** and pick the file as it is, no unpacking. Choose "No" to the extra settings.
4. Turn the volume down, plug in the DAC and the network cable, and turn the Pi on.
5. "Beta-OS" shows up in ETA by itself. Play music, and turn the volume up slowly.

**Or update a Pi that has 1.2.0-beta.1 or later:** download `beta-os-1.2.4-beta.1.update` and drop it on the window of ETA Player. If the new version doesn't start, the Pi goes back by itself.

**You need:** a Raspberry Pi 4, a USB DAC, a network cable, and a computer with [ETA](https://github.com/etaaudio/ETA/releases/latest).

**Tested on GitHub, in an emulator:** a minute of music without a gap, the DAC pulled for 3 and 30 seconds, buffers from 3 to 300 ms, USB cycles of 1, 5 and 10 ms, songs sent ahead, and an update over the network.

**Known issue:** now and then the music stops for about 1.6 seconds and goes on by itself: [what we tried](https://github.com/etaaudio/beta-os/blob/main/docs/results/stops-and-starts/README.md).

**Not in it yet:** native DSD, HATs, Wi-Fi on the Pi, the full hardening we want.

If something goes wrong, `RESULTS.TXT` on the card says what happened. Read it before you share it, as it may name your devices. Licences and sources of the parts from others: `NOTICE.md`.
