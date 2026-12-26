<p align="center"><img src="https://raw.githubusercontent.com/etaaudio/ETA/main/docs/images/logo/eta-player.png" alt="βETA OS logo" width="128"></p>
<h1 align="center">βETA OS</h1>
<p align="center">A Raspberry Pi 4 that plays your music to a USB DAC, built on FreeBSD.</p>

<p align="center"><b><a href="https://github.com/etaaudio/beta-os/releases/latest">Download βETA OS</a></b></p>

**New to this? Start with [ODE](https://github.com/etaaudio/open-design-endpoint-gentoo) instead.** It works on more Pis and has a web page for everything. βETA OS does the same job as [Lyte OS](https://github.com/etaaudio/lyte-os), on FreeBSD instead of Linux. Nobody expects it to sound different.

## What you need

- A **Raspberry Pi 4** and a **USB DAC**
- A **spare** SD card: everything on it is erased
- A network cable, straight from the Pi to your computer
- [ETA](https://github.com/etaaudio/ETA/releases/latest) on a Mac or Windows PC

## Set it up

1. **Download** the file that ends in `card.img.xz` from the [download page](https://github.com/etaaudio/beta-os/releases/latest). No need to unpack it.
2. **Write it to the card** with [Raspberry Pi Imager](https://www.raspberrypi.com/software/): choose **Use custom** and pick the file. If it offers extra settings, skip them.
3. Turn your amp **down**.
4. Put the card in the Pi. Connect the DAC to a blue USB socket, then the network cable straight to your computer, then the power.
5. **Beta-OS** shows up in ETA Player by itself. Play, and turn the amp up slowly.

New versions come over the network: press **Check for update** in ETA Player on a Mac. More help: [how to use the card](docs/music-card.md).

Version 1.2.0 was tried on one Pi 4 with one DAC, from a Mac. The newest version hasn't been tried on a real Pi yet. Under the [MIT licence](LICENSE); FreeBSD and the Pi's start-up files keep [their own](NOTICE.md).

---

**[Advanced](docs/ADVANCED.md)**: measurements, how it works, its history and tests, and what is where.
