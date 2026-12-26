# βETA OS: advanced

[Back to the simple page](../README.md)

A small system for the Raspberry Pi 4 with one job: it takes ETA audio from the network cable and plays it bit-perfect on a USB DAC. It does what
[Lyte OS](https://github.com/etaaudio/lyte-os) does, but on FreeBSD instead of Linux. "βETA" is its name; it is no longer a test version.

**[Download βETA OS](https://github.com/etaaudio/beta-os/releases/latest)** and [how to use it](music-card.md). For a **spare** SD card: everything on it is erased. From 1.2.0 on, new
versions come over the network: press "Check for update" in ETA Player.

**New here?** [Its history and tests](history.md), on one page.

**Tried on one Raspberry Pi 4 with one DAC**, a Schiit Eitr 2, from a Mac. Nobody expects it to sound different from Lyte OS or ODE.

## Where it stands

Measured on a real Raspberry Pi 4 with a Schiit Eitr 2 over the cable, card `beta-os-music8`. Version 1.1.0 has the same kernel and programs; 1.2.0 adds updates and repairs, 1.2.1 longer USB cycles to choose from (not measured on a real Pi).

| | |
|---|---|
| Interrupts, whole system, playing | **5 to 9 a second** once settled: 5 to 7 with a buffer of 300 ms, the same at 44.1 and 192 kHz ([details](results/zeeflow-conditions/README.md)), 6 to 9 with 2 to 20 ms ([details](results/fast-mode/README.md)). More for some seconds after a start or a change |
| Interrupts, sound core | **1 a second** |
| Memory in use | 86 to 89 MB |
| Programs | 2 |
| Start-up, by the kernel's own clock | 4.7 s, measured on an earlier card |
| Card image | 7 MB |

**Suggested:** a buffer of 20 ms; 5 ms for low latency.

| Buffer, sends of 0.5 ms | Gaps | Played for |
|---|---|---|
| 20 ms (the default) | 0 | 20 s |
| 10 ms | 0 | 20 s |
| **5 ms** | **0** | **6.5 minutes of music**, and 20 s twice |
| 4 ms | 0 | 20 s, once |
| 3 ms | 2 | 20 s |
| 2 ms | 35 | 20 s |

**How the interrupts came down**, on the same Pi:

| Card | Interrupts a second |
|---|---|
| Standard FreeBSD 15.1 | about 33,000 |
| Our small kernel, the sound core does its own USB work | 164 to 187 |
| The sound core also collects the network's packets | 8 to 10 |
| Today: the cores shared out as in ODE | 5 to 9 |

The price: the sound core never rests. What that costs in heat and power hasn't been measured.

**Ten minutes** of music at 20 ms passed with 0 gaps on two earlier cards, with sends of 0.5 ms and of 4 ms. The newest card has had short tests and the 6.5 minutes above.
**Not shown yet:** rare gaps over hours, other DACs, rates above 192 kHz.
**Not in it yet:** native DSD, the full hardening we want, HATs such as the Pi2AES.

## How it works

- **Base:** FreeBSD 15.1. NetBSD and OpenBSD don't let a program send sound straight to a USB DAC.
- **One small kernel file** with everything in it, built by GitHub for the Pi 4's own processor. It runs from memory and writes only its notes and updates to the card.
- **Seven changes to FreeBSD** (`kernel/*.patch`): the sound core collects USB's reports and the network's packets itself, and its clock stops.
- **Four cores:** 0 for USB and the system, 1 for the other program, 2 for the network's interrupts (idle, as the sound core collects), 3 for sound alone.

## What is where

| Read | For |
|---|---|
| [docs/designs/update-from-eta-player.md](designs/update-from-eta-player.md) | How updates over the network work, and how the Pi goes back if one fails |
| [docs/results](results/README.md) | Everything we tried, newest first, with the numbers, failures included. A diary: older entries keep the numbers of their day |
| [docs/music-card.md](music-card.md) | How to use the card |
| [kernel](../kernel) | The small kernel, its changes, the first program, and the tests GitHub runs |
| [rx](../rx) | The receiver. ETA's rules in it are Lyte OS's own |
| [compilers](../compilers) | Which compiler and settings make it fastest |
| [docs/research.md](research.md) | What FreeBSD, NetBSD and OpenBSD can do on a Pi 4, from their own code |
| [docs/designs](designs) | The plans as they were written, before most of the work |
| [usbtest](../usbtest/README.md), [compare](../compare) | The first tests: FreeBSD to a DAC with a test tone, and three systems in an emulator |

## The ETA system

βETA OS is a receiver, like Lyte OS and [ODE](https://github.com/etaaudio/open-design-endpoint-gentoo). It uses [eta-usb](https://github.com/etaaudio/eta-usb),
and through Lyte OS [eta-protocol](https://github.com/etaaudio/eta-protocol). To play music today, start at [ETA](https://github.com/etaaudio/ETA).

## Licence

MIT, see `LICENSE`. FreeBSD and the Pi's start-up files on the card keep their own licences: see [NOTICE.md](../NOTICE.md).
