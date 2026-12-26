A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name. **This is a test version.** The normal version is still [1.2.2](https://github.com/etaaudio/beta-os/releases/tag/v1.2.2).

**New in 1.2.4-beta.2: the red light goes off when all is well**

| Green light | Red light | Meaning |
|---|---|---|
| Steady | Off | It works, and the DAC is taking sound |
| Fast blinking | On | Still starting, a check failed, or no working DAC |
| Off, or slow repeating flashes | | It didn't start |

When music starts or the USB cycle changes, the green light blinks and the red one comes back for about 2 seconds, because the DAC starts again then. It won't sound different.

**Good to know:** the Pi also uses its red light to warn about a weak power supply. While it is off, you won't see that.

**The green light, new in 1.2.4-beta.1, worked on a real Pi. Nobody has seen the red one go off yet:** the emulator has no lights. If it can't be switched, it stays on and the music should play as before.

**Please check on your Pi**
1. The red light goes off once the green one is steady, and stays off while music plays.
2. Pull the DAC: green blinks, red comes back. Plug it in again: green is steady, red goes off.
3. While music plays, press `o` in `eta-tui`: about 5 to 9 interrupts a second.

**Not explained yet:** in the emulator, one processor core's clock now and then runs at 30 to 60 a second instead of 5 to 20. We saw it in two runs on a Mac and one on GitHub with 1.2.4-beta.1, and with older versions too. The music had no gaps from it on GitHub. If point 3 shows much more than 9, please tell us.

**Also in it, from 1.2.3:** it can store whole songs that a coming version of ETA Player sends ahead. That hasn't run on a real Pi yet either.

**Put it on a card**
1. Download `beta-os-1.2.4-beta.2-card.img.xz` (7 MB). The `.update` file isn't needed for this.
2. Use a **spare** SD card of 128 MB or more, not your ODE or Lyte OS card: everything on it is erased.
3. In Raspberry Pi Imager choose **Use custom** and pick the file as it is, no unpacking. Choose "No" to the extra settings.
4. Turn the volume down, plug in the DAC and the network cable, and turn the Pi on.
5. "Beta-OS" shows up in ETA by itself. Play music, and turn the volume up slowly.

**Or update a Pi that has 1.2.0-beta.1 or later:** download `beta-os-1.2.4-beta.2.update` and drop it on the window of ETA Player. If the new version doesn't start, the Pi goes back by itself.

**You need:** a Raspberry Pi 4, a USB DAC, a network cable, and a computer with [ETA](https://github.com/etaaudio/ETA/releases/latest).

**Tested on GitHub, in an emulator:** a minute of music without a gap, the DAC pulled for 3 and 30 seconds, buffers from 3 to 300 ms, USB cycles of 1, 5 and 10 ms, songs sent ahead, and an update over the network.

**Known issue:** now and then the music stops for about 1.6 seconds and goes on by itself: [what we tried](https://github.com/etaaudio/beta-os/blob/main/docs/results/stops-and-starts/README.md).

**Not in it yet:** native DSD, HATs, Wi-Fi on the Pi, the full hardening we want.

If something goes wrong, `RESULTS.TXT` on the card says what happened. Read it before you share it, as it may name your devices. Licences and sources of the parts from others: `NOTICE.md`.
