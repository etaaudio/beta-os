**A test version.** The normal version is still [1.1.0](https://github.com/etaaudio/beta-os/releases/tag/v1.1.0).

- **Music should start sooner when the sample rate changes**, for example from 44.1 to 192 kHz. That took about 1.7 seconds: the Pi was silent for too long while it switched the DAC, so
  the Mac gave up and started over. In a simulation it now takes 0.2 to 0.5 seconds.
- **`SHA256SUMS`** lists the checksums of the two files, so a later ETA Player can check for updates without GitHub's limit on requests.

**Tested:** in an emulator, with music and with a whole update. **Not tested on a real Pi yet:** this version, and so the shorter start.

**If your Pi runs 1.2.0-beta.2 or later:** update it from ETA Player (ETA 1.1.7 or later). The music stops for about a minute.

**With a new card:** write `beta-os-1.2.0-beta.4-card.img.xz` to a spare SD card of 128 MB or more with Raspberry Pi Imager. Everything on that card is erased. For the Raspberry Pi 4.
