# βETA OS

Research: can a BSD kernel do what [Lyte OS](https://github.com/etaaudio/lyte-os) does with Linux? The job is the same. A Raspberry
Pi 4 takes ETA audio from the network cable and plays it bit-perfect on a USB DAC.

**Status (2026-12-23): a plan, two tests and a first small kernel, nothing to install.** They play a test tone in an emulator, not ETA music. Nothing here has run on a Pi yet. It may fail, and then what we learned is the result.
Nobody expects it to sound different from Lyte OS or ODE.

- **Base:** FreeBSD. NetBSD and OpenBSD don't let a program send sound straight to a USB DAC.
- **Goal:** one hardened kernel file with everything in it, running from memory, with all that makes Lyte OS good.
- **Biggest risk:** FreeBSD's clock keeps ticking on a busy processor core. That alone would pass our limit of 200 interrupts a second.

| Read | For |
|---|---|
| [docs/research.md](docs/research.md) | What FreeBSD, NetBSD and OpenBSD can do on a Pi 4, from their own code |
| [usbtest](usbtest/README.md) | Test 1: does FreeBSD play straight to your DAC? For a spare SD card |
| [docs/designs/first-music-card.md](docs/designs/first-music-card.md) | The plan for the first card that plays ETA music |
| [kernel](kernel) | The small kernel: 7 MB with everything in it, built by GitHub |
| [compare](compare) | Interrupts of Lyte OS, ODE and FreeBSD, and Lyte OS's cores, on GitHub |
| [docs/results](docs/results/README.md) | Everything we tried, with the numbers, failures included |
| [docs/designs/beta-os.md](docs/designs/beta-os.md) | The draft plan: what we want, in what order, and when to stop |

## The ETA system

βETA OS will be a receiver, like Lyte OS and [ODE](https://github.com/etaaudio/open-design-endpoint-gentoo). It uses
[eta-usb](https://github.com/etaaudio/eta-usb), and will link to [eta-protocol](https://github.com/etaaudio/eta-protocol) once there is code. To play music today, start at
[ETA](https://github.com/etaaudio/ETA).

## Licence

MIT, see `LICENSE`. FreeBSD keeps its own licences, mostly BSD.
