**A test version.** The normal version is still [1.1.0](https://github.com/etaaudio/beta-os/releases/tag/v1.1.0).

**New: this card can take updates over the network.** You write this one to an SD card by hand; later versions no longer need the card to leave the Pi.

- **ETA can't send updates yet.** That comes in a later test version of ETA.
- **An update is tried once.** If nobody confirms the new system within three minutes, the Pi goes back to the old one by itself.
- **Only signed updates are taken**, and only newer ones. The card never looks for updates.
- **An update may keep the music off for 10 minutes at most.**
- **Also in it:** the repairs of 1.1.1-beta.1 for a DAC that stayed silent.

**Tested:** a whole update in an emulator, with a power cut, a damaged file, a wrong signature, going back and keeping. On a real Pi 4, trying a system once and going
back. **Not tested on a real Pi yet:** this card itself, and a whole update over the network.

**To use it:** write `beta-os-1.2.0-beta.3-card.img.xz` to a spare SD card of 128 MB or more with Raspberry Pi Imager. Everything on that card is erased. For the Raspberry Pi 4.
The `.update` file is for updating later and isn't needed now.
