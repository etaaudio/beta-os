A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name; this is a normal release.

**New in 1.2.0**
- **Updates over the network.** From this version on, the card stays in the Pi: press "Check for update" beside the receiver in ETA Player (ETA 1.1.7 or later). It only looks when you press it.
- **If an update goes wrong,** the Pi goes back to the version before it by itself, after about three minutes.
- **Two repairs for unusual DACs:** one that takes no sound no longer restarts the receiver every 12 seconds, and ones that report their speed in another scale are followed.
- **Music should start sooner when the sample rate changes.** That took about 1.7 seconds. So far this is only shown in a simulation: 0.2 to 0.5 seconds.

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
- 1.2.0-beta.3, the version just before the shorter start: it was put on the Pi by an update from ETA Player, and plays music
- two updates over the network, and a start after the power was off
- on versions before it: 5 to 9 interrupts a second while playing; 6.5 minutes of music at 5 ms and 10 minutes at 20 ms without gaps

**Shown only in an emulator:** this exact version, with music and a whole update; a power cut while an update is being saved; damaged and wrongly signed updates being refused.

**Shown only in a simulation:** the shorter start, and the two DAC repairs.

**Not tested:** other DACs, a Windows or Linux computer, hours of play, rates above 192 kHz, heat. The sound core never rests, so the Pi may run warmer.

**Not in it yet:** native DSD, HATs, Wi-Fi on the Pi, the full hardening we want.

**Good to know:** any computer with ETA on the same network can pair by itself, and can also send an update, but the Pi only takes ones signed by us. If something goes wrong, `RESULTS.TXT` on the card says what happened. Read it before you share it, as it may name your devices.

Licences and sources of the parts from others: `NOTICE.md`.
