A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name; this is a normal release.

**New in 1.2.0**
- **Updates over the network.** From this version on, the card stays in the Pi: press "Check for update" beside the receiver in ETA Player (ETA 1.1.7 or later). It only looks when you press it.
- **If an update goes wrong,** the Pi goes back to the version before it by itself, after about three minutes.
- **Two repairs for unusual DACs:** one that takes no sound no longer restarts the receiver every 12 seconds, and ones that report their speed in another scale are followed.
- **Music starts sooner when the sample rate changes:** 0.2 to 0.3 seconds from 44.1 to 192 kHz, measured on a real Pi. It was about 1.7.

**Do you have a Pi with 1.2.0-beta.1 or later?** Update it from ETA Player.
**From 1.1.1-beta.1 or older, 1.1.0 included?** Write the card again, this one time.

**Put it on a card**
1. Download `beta-os-1.2.0-card.img.xz` (7 MB). The `.update` file isn't needed for this.
2. Use a **spare** SD card of 128 MB or more: everything on it is erased.
3. In Raspberry Pi Imager choose **Use custom** and pick the file as it is, no unpacking. Choose "No" to the extra settings.
4. Turn the volume down, plug in the DAC and the network cable, and turn the Pi on.
5. "Beta-OS" shows up in ETA by itself. Play music, and turn the volume up slowly.

**You need:** a Raspberry Pi 4, a USB DAC, a network cable, and a computer with [ETA](https://github.com/etaaudio/ETA/releases/latest).

**Suggested settings:** a 20 ms buffer, which it starts with. For low latency, 5 ms. Less than that may have gaps.

**What a real Pi has shown:** one Raspberry Pi 4, one DAC (Schiit Eitr 2), one Mac.
- this version: put on the Pi by an update from ETA Player, then 15 minutes of nearly silent streaming without a gap, and 5 changes between 44.1 and 192 kHz
- three updates over the network in all, and a start after the power was off
- on versions before it: 5 to 9 interrupts a second while playing; 6.5 minutes of music at 5 ms and 10 minutes at 20 ms without gaps

**Shown only in an emulator:** a power cut while an update is being saved; damaged and wrongly signed updates being refused.

**Shown only in a simulation:** the two DAC repairs.

**Known issue:** now and then the music stops for about 1.6 seconds and goes on by itself. This happened twice on the evening of the release, and with older versions too. The cause isn't known yet: [what we tried](https://github.com/etaaudio/beta-os/blob/main/docs/results/2026-12-24-stops-and-starts/README.md).

**Not tested:** other DACs, a Windows or Linux computer, hours of play, rates above 192 kHz, heat. The sound core never rests, so the Pi may run warmer.

**Not in it yet:** native DSD, HATs, Wi-Fi on the Pi, the full hardening we want.

**Good to know:** any computer with ETA on the same network can pair by itself, and can also send an update, but the Pi only takes ones signed by us. If something goes wrong, `RESULTS.TXT` on the card says what happened. Read it before you share it, as it may name your devices.

Licences and sources of the parts from others: `NOTICE.md`.
