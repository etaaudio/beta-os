A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name; this is a normal release.

**New in 2.0.0, since 1.2.2**
- **It stores whole songs.** With ETA Player on the Mac and its play mode "Stored", the Pi keeps whole songs in its memory, all of it but 100 MB, and plays on when the network is weak or gone for a while. Calculated for a Pi with 1 GB: about half an hour at 44.1 kHz or 7 minutes at 192 kHz; with 4 GB nearly 3 hours or 38 minutes.
- **The lights tell how it is.** Green steady and red off: all is well. Green blinking: still starting, or no working DAC. When music starts, green blinks and red comes back for about 2 seconds. The Pi also uses its red light to warn about a weak power supply; while it is off, you won't see that.
- **Fixed since the test versions:** a second program on the same computer, such as BAE Sender, could end a stored song.

All ETA projects carry the number 2.0 now. It still plays with ETA 1.1 and 1.2, and it won't sound different.

**Do you have a Pi with 1.2.0-beta.1 or later?** Update it from ETA Player.
**From 1.1.1-beta.1 or older, 1.1.0 included?** Write the card again, this one time.

**Put it on a card**
1. Download `beta-os-2.0.0-card.img.xz` (7 MB). The `.update` file isn't needed for this.
2. Use a **spare** SD card of 128 MB or more: everything on it is erased.
3. In Raspberry Pi Imager choose **Use custom** and pick the file as it is, no unpacking. Choose "No" to the extra settings.
4. Turn the volume down, plug in the DAC and the network cable, and turn the Pi on.
5. "Beta-OS" shows up in ETA by itself. Play music, and turn the volume up slowly.

**You need:** a Raspberry Pi 4, a USB DAC, a network cable, and a computer with [ETA](https://github.com/etaaudio/ETA/releases/latest).

**Suggested settings:** a 20 ms buffer, which it starts with. For low latency, 5 ms. Less than that may have gaps.

**What a real Pi has shown:** one Raspberry Pi 4, one DAC (Schiit Eitr 2), one Mac.
- With 1.2.4-beta.2: stored music at 192 kHz played on without a gap while the network cable was out for 38 seconds, and went on when it was back.
- With 1.2.4-beta.1: the green light.
- With 1.2.0: 15 minutes of nearly silent streaming without a gap, 5 changes between 44.1 and 192 kHz, and three updates over the network. If an update doesn't start, the Pi goes back to the version before it by itself.

**Not tried on a real Pi yet:** this exact version with its fix, the red light, and playing in sync with other receivers.

**Shown on a computer:** two receivers with this code and pretend DACs stay 8 to 12 millionths of a second together. In an emulator: music, songs sent ahead with lost packets and without a network, and an update over the network.

**Known issue:** now and then the music stops for about 1.6 seconds and goes on by itself. This happened twice in one evening, and with older versions too. The cause isn't known yet.

**Not tested:** other DACs, a Windows or Linux computer, hours of play, "Stored" for more than minutes, rates above 192 kHz, heat. The sound core never rests, so the Pi may run warmer.

**Not in it yet:** native DSD, HATs, Wi-Fi on the Pi, the full hardening we want.

**Good to know:** any computer with ETA on the same network can pair by itself, and can also send an update, but the Pi only takes ones signed by us. If something goes wrong, `RESULTS.TXT` on the card says what happened. Read it before you share it, as it may name your devices.

Licences and sources of the parts from others: `NOTICE.md`.
