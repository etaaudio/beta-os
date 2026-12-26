A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name. **This is a test version:** its new part has only run on computers and in an emulator so far.

**New in 1.2.3**
- **It can store whole songs.** A coming version of ETA Player on the Mac sends whole songs ahead, for weak Wi-Fi. The Pi keeps them in its memory, all of it but 100 MB, and plays on without a network. Lost packets are sent again. Calculated for a Pi with 1 GB: about half an hour at 44.1 kHz or 7 minutes at 192 kHz; with 4 GB nearly 3 hours or 38 minutes.

It needs that ETA, which isn't out yet: with ETA 1.2.6 and older everything plays as before. It won't sound different.

**Do you have a Pi with 1.2.0-beta.1 or later?** The update button in ETA Player offers test versions only to Pis that already run one. From 1.2.0, 1.2.1 or 1.2.2, download `beta-os-1.2.3.update` and drop it on the window of ETA Player.
**From 1.1.1-beta.1 or older, 1.1.0 included?** Write the card again, this one time.

**Put it on a card**
1. Download `beta-os-1.2.3-card.img.xz` (7 MB). The `.update` file isn't needed for this.
2. Use a **spare** SD card of 128 MB or more: everything on it is erased.
3. In Raspberry Pi Imager choose **Use custom** and pick the file as it is, no unpacking. Choose "No" to the extra settings.
4. Turn the volume down, plug in the DAC and the network cable, and turn the Pi on.
5. "Beta-OS" shows up in ETA by itself. Play music, and turn the volume up slowly.

**You need:** a Raspberry Pi 4, a USB DAC, a network cable, and a computer with [ETA](https://github.com/etaaudio/ETA/releases/latest).

**Suggested settings:** a 20 ms buffer, which it starts with. For low latency, 5 ms. Less than that may have gaps.

**Not tried on a real Pi yet:** this version, playing in sync, and USB cycles of 5 and 10 ms.

**Shown in an emulator:** 30 s of music with 2 % of the packets lost, and with no network for 15 s, played without a gap. All of the memory was filled with a song, and given back. An update over the network works.

**What a real Pi has shown with 1.2.0:** one Raspberry Pi 4, one DAC (Schiit Eitr 2), one Mac: 15 minutes of nearly silent streaming without a gap, 5 changes between 44.1 and 192 kHz, and three updates over the network. If an update doesn't start, the Pi goes back to the version before it by itself.

**Known issue:** now and then the music stops for about 1.6 seconds and goes on by itself. This happened twice in one evening, and with older versions too. The cause isn't known yet: [what we tried](https://github.com/etaaudio/beta-os/blob/main/docs/results/stops-and-starts/README.md).

**Not tested:** other DACs, a Windows or Linux computer, hours of play, rates above 192 kHz, heat. The sound core never rests, so the Pi may run warmer.

**Not in it yet:** native DSD, HATs, Wi-Fi on the Pi, the full hardening we want.

**Good to know:** any computer with ETA on the same network can pair by itself, and can also send an update, but the Pi only takes ones signed by us. If something goes wrong, `RESULTS.TXT` on the card says what happened. Read it before you share it, as it may name your devices.

Licences and sources of the parts from others: `NOTICE.md`.
