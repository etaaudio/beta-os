A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name. **This is a test version**, for people whose DAC doesn't show up behind a USB isolator. Everyone else: stay on [2.4.0](https://github.com/etaaudio/beta-os/releases/tag/v2.4.0).

**New in 2.4.1-beta.2: ETA shows the USB error.** When no DAC is found, the place of the DAC's name can now say "no DAC: nothing on USB, last error TIMEOUT". Then something is probably plugged in, but it doesn't answer properly. The error can be an old one: for a clean answer, start the Pi again with everything plugged in. Not tried on a real Pi yet.

**From 2.4.1-beta.1, since 2.4.0**
- **It gives a DAC more time to wake up:** 2 seconds after it is plugged in, and longer pauses while they get to know each other. So a DAC shows up about 2 seconds later than before.
- **It says when a DAC is too slow:** "no DAC: not high speed", where it said "nothing on USB". Many USB isolators only let 12 Mbit/s through, and this system needs 480. No setting can change that: it takes another isolator.
- **`RESULTS.TXT` says more** about a DAC that would not connect when the Pi started.

It won't sound different.

**Not tried on a real Pi yet, nor with any isolator.** The longer times are a first guess and may not help. Two isolators in a row can also weaken the signal too much, or give a DAC too little power. Waiting longer doesn't repair that.

**Update a Pi that has 1.2.0-beta.1 or later**
1. Download `beta-os-2.4.1-beta.2.update`.
2. Drop it on the window of ETA Player. "Check for update" doesn't offer test versions to a Pi with a normal version.
3. If the new version doesn't start, the Pi goes back by itself.

**Then please try, with the DAC switched on**
1. Both isolators. If the DAC doesn't show up, pull its USB cable and plug it in again.
2. Each isolator alone, then none.
3. Tell us which of these worked, what ETA shows as the DAC's name, and the isolators' makes and models. If it still fails, start the Pi once more with both isolators in place, wait a minute, and send us `RESULTS.TXT` from the card. Read it before you share it, as it may name your devices.

**Or put it on a card:** write `beta-os-2.4.1-beta.2-card.img.xz` to a **spare** SD card of 128 MB or more with Raspberry Pi Imager (**Use custom**, "No" to the extra settings). Everything on that card is erased.

**You need:** a Raspberry Pi 4, a USB DAC, a network cable, and a computer with [ETA](https://github.com/etaaudio/ETA/releases/latest).

**Known issue:** now and then the music stops for about 1.6 seconds and goes on by itself. The cause isn't known yet.

Licences and sources of the parts from others: `NOTICE.md`.
