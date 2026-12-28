A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name; this is a normal release.

**New in 2.4.0, since 2.0.0**
- **Another computer can't get in between two of your songs** any more. One that takes over on purpose still can.
- **A format your DAC refuses** no longer stops the music for good: after three tries the song plays in another one.
- **A DAC pulled out just between two songs** no longer brings an old song back later.
- **A small safety fix** in how it reads messages from the network: a part that is missing from a message can't be mistaken for one that is there.
- **The number.** All ETA projects carry 2.4 now. That is why it jumps from 2.0.

It won't sound different. 2.0.0 speaks the same language as ETA 2.4.0, so there is no hurry to update. Crossfeed, dither, radio and DSD made into PCM are done by ETA on your computer.

**Do you have a Pi with 1.2.0-beta.1 or later?** Update it from ETA Player.
**From 1.1.1-beta.1 or older, 1.1.0 included?** Write the card again, this one time.

**Put it on a card**
1. Download `beta-os-2.4.0-card.img.xz` (7 MB). The `.update` file isn't needed for this.
2. Use a **spare** SD card of 128 MB or more: everything on it is erased.
3. In Raspberry Pi Imager choose **Use custom** and pick the file as it is, no unpacking. Choose "No" to the extra settings.
4. Turn the volume down, plug in the DAC and the network cable, and turn the Pi on.
5. "Beta-OS" shows up in ETA by itself. Play music, and turn the volume up slowly.

**You need:** a Raspberry Pi 4, a USB DAC, a network cable, and a computer with [ETA](https://github.com/etaaudio/ETA/releases/latest).

**Suggested settings:** a 20 ms buffer, which it starts with. For low latency, 5 ms. Less than that may have gaps.

**What a real Pi has shown:** one Raspberry Pi 4, one DAC (Schiit Eitr 2), one Mac.
- With this version: the update from ETA Player, over the network, and music after it.
- With an earlier version and ETA 2.3.0: DSD256 made into PCM, whole songs stored on the Pi, jumping within a song, and going on to the next one. No dropouts were counted.
- With 1.2.4-beta.2: stored music at 192 kHz played on without a gap while the network cable was out for 38 seconds, and went on when it was back.
- With 1.2.4-beta.1: the green light.
- With 1.2.0: 15 minutes of nearly silent streaming without a gap, 5 changes between 44.1 and 192 kHz, and three updates over the network. If an update doesn't start, the Pi goes back to the version before it by itself.

**Not tried on a real Pi yet:** the three rare cases that this version fixes, and playing in sync with other receivers.

**Shown on a computer:** the three fixes, with a pretend DAC and network. Two receivers with this code and pretend DACs stay 8 to 12 millionths of a second together. In an emulator: music, songs sent ahead with lost packets and without a network, and an update over the network.

**Known issue:** now and then the music stops for about 1.6 seconds and goes on by itself. This happened twice in one evening, and with older versions too. The cause isn't known yet.

**Not tested:** other DACs, a Windows or Linux computer, hours of play, "Stored" for more than minutes, rates above 192 kHz, heat. The sound core never rests, so the Pi may run warmer.

**Not in it yet:** native DSD, HATs, Wi-Fi on the Pi, the full hardening we want.

**Good to know:** any computer with ETA on the same network can pair by itself, and can also send an update, but the Pi only takes ones signed by us. If something goes wrong, `RESULTS.TXT` on the card says what happened. Read it before you share it, as it may name your devices.

Licences and sources of the parts from others: `NOTICE.md`.
