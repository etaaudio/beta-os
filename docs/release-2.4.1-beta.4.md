A small system for the Raspberry Pi 4 with one job: ETA in from the network cable, bit-perfect out to a USB DAC. "βETA" is its name. **This is a test version.** Everyone else: stay on [2.4.0](https://github.com/etaaudio/beta-os/releases/tag/v2.4.0).

**New since 2.4.1-beta.3**
- **It can take ODE from a file you drop on ETA Player.** ODE goes into the empty space behind βETA OS on the same card, so the card needs about 1 GB. βETA OS stays. The file for it comes separately.

It won't sound different. **Tested in an emulator only, not on a real Pi yet.**

**Update a Pi that has 1.2.0-beta.1 or later**
1. Download `beta-os-2.4.1-beta.4.update`.
2. Drop it on the window of ETA Player.
3. If the new version doesn't start, the Pi goes back by itself.

**A new card:** `beta-os-2.4.1-beta.4-card.img.xz`, for a spare card of 128 MB or more.

**You need:** a Raspberry Pi 4, a USB DAC, a network cable, and a computer with [ETA](https://github.com/etaaudio/ETA/releases/latest).

**Known issue:** now and then the music stops for about 1.6 seconds and goes on by itself. The cause isn't known yet.

Licences and sources of the parts from others: `NOTICE.md`.
