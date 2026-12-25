A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name; this is a normal release.

**New in 1.2.2**
- **It plays in sync with other receivers.** With ETA 1.2.0, a receiver you turn on joins the music by itself. The first receiver plays every sample as it is; the others now and then leave out or repeat one to stay with it, so they aren't bit-perfect while several play. One Pi by itself plays as before.

If you have one receiver, you don't need this version, and it won't sound different.

**Do you have a Pi with 1.2.0-beta.1 or later?** Update it from ETA Player.
**From 1.1.1-beta.1 or older, 1.1.0 included?** Write the card again, this one time.

**Put it on a card**
1. Download `beta-os-1.2.2-card.img.xz` (7 MB). The `.update` file isn't needed for this.
2. Use a **spare** SD card of 128 MB or more: everything on it is erased.
3. In Raspberry Pi Imager choose **Use custom** and pick the file as it is, no unpacking. Choose "No" to the extra settings.
4. Turn the volume down, plug in the DAC and the network cable, and turn the Pi on.
5. "Beta-OS" shows up in ETA by itself. Play music, and turn the volume up slowly.

**You need:** a Raspberry Pi 4, a USB DAC, a network cable, and a computer with [ETA](https://github.com/etaaudio/ETA/releases/latest).

**Suggested settings:** a 20 ms buffer, which it starts with. For low latency, 5 ms. Less than that may have gaps.

**Not tried on a real Pi yet:** this version, playing in sync, and USB cycles of 5 and 10 ms.

**Shown on a computer:** two receivers with this code and pretend DACs, played to by ETA's own sender, stay 8 to 12 millionths of a second together. Two real, different DACs may be further apart, as a DAC doesn't say how long it takes itself. In an emulator: music, and an update over the network.

**What a real Pi has shown with 1.2.0:** one Raspberry Pi 4, one DAC (Schiit Eitr 2), one Mac: 15 minutes of nearly silent streaming without a gap, 5 changes between 44.1 and 192 kHz, and three updates over the network. If an update doesn't start, the Pi goes back to the version before it by itself.

**Known issue:** now and then the music stops for about 1.6 seconds and goes on by itself. This happened twice on the evening of 24 December, and with older versions too. The cause isn't known yet: [what we tried](https://github.com/etaaudio/beta-os/blob/main/docs/results/2026-12-24-stops-and-starts/README.md).

**Not tested:** other DACs, a Windows or Linux computer, hours of play, rates above 192 kHz, heat. The sound core never rests, so the Pi may run warmer.

**Not in it yet:** native DSD, HATs, Wi-Fi on the Pi, the full hardening we want.

**Good to know:** any computer with ETA on the same network can pair by itself, and can also send an update, but the Pi only takes ones signed by us. If something goes wrong, `RESULTS.TXT` on the card says what happened. Read it before you share it, as it may name your devices.

Licences and sources of the parts from others: `NOTICE.md`.
