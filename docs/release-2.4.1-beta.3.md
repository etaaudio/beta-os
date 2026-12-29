A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name. **This is a test version**, for people whose DAC doesn't show up behind a USB isolator, and for trying ODE from the same card. Everyone else: stay on [2.4.0](https://github.com/etaaudio/beta-os/releases/tag/v2.4.0).

**New since 2.4.1-beta.1**
- **ETA shows the USB error.** When no DAC is found, the place of the DAC's name can now say "no DAC: nothing on USB, last error TIMEOUT". Then something is probably plugged in, but it doesn't answer properly. The error can be an old one: for a clean answer, start the Pi again with everything plugged in.
- **It can start another system from the same card, once.** Only the card with ODE below uses it. After an update you won't notice it: dropping an ODE file on βETA OS doesn't work yet.

It won't sound different. **Tested in an emulator only, not on a real Pi yet,** nor with any isolator.

**Update a Pi that has 1.2.0-beta.1 or later**
1. Download `beta-os-2.4.1-beta.3.update`.
2. Drop it on the window of ETA Player. A Pi with a test version also gets it with "Check for Update".
3. If the new version doesn't start, the Pi goes back by itself.

**If your DAC doesn't show up,** start the Pi with it plugged in and switched on. Tell us what ETA shows as the DAC's name, and send us `RESULTS.TXT` from the card. Read it before you share it, as it may name your devices.

**Try βETA OS and ODE from one card**
1. Write `beta-os-2.4.1-beta.3-with-ode-test-card.img.xz` to a **spare** SD card of 2 GB or more with Raspberry Pi Imager (**Use custom**, "No" to the extra settings). Everything on that card is erased.
2. Start the Pi 4 with it. βETA OS starts, and about 90 seconds later the Pi restarts into ODE.
3. Give it 2 minutes, then open `http://ode.local`. The password is `audio`. ODE uses Linux's own USB sound driver, so see whether it finds your DAC.
4. Restart the Pi, or switch it off and on: βETA OS is back. It starts ODE only once. To try again, delete `RESULTS.TXT` from the card.

**Don't install ODE's updates on that card.** They don't work there yet. To stay with ODE, write [its own card](https://github.com/etaaudio/open-design-endpoint-gentoo/releases).

**βETA OS alone on a card:** `beta-os-2.4.1-beta.3-card.img.xz`, for a spare card of 128 MB or more.

**You need:** a Raspberry Pi 4, a USB DAC, a network cable, and a computer with [ETA](https://github.com/etaaudio/ETA/releases/latest).

**Known issue:** now and then the music stops for about 1.6 seconds and goes on by itself. The cause isn't known yet.

Licences and sources of the parts from others: `NOTICE.md`.
