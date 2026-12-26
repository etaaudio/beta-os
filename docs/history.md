# βETA OS: its history and tests

βETA OS turns a Raspberry Pi 4 into a small music receiver. ETA on a computer sends the music over a network cable, and the Pi passes it on, unchanged, to a USB DAC.
It does nothing else: two programs and one small FreeBSD kernel. The aim is as little going on in the Pi as possible while it plays. Nobody expects it to sound different
from [Lyte OS](https://github.com/etaaudio/lyte-os) or [ODE](https://github.com/etaaudio/open-design-endpoint-gentoo).

**[Download the stable version](https://github.com/etaaudio/beta-os/releases/latest)** (7 MB) · [How to use it](music-card.md) · [Every test in detail](results/README.md)

## The short version

An interrupt is a moment when the hardware makes the processor drop what it's doing. Fewer means a quieter system. Interrupts a second in the whole Pi, playing music:

| Version | Interrupts a second |
|---|---|
| Standard FreeBSD 15.1 | about 33,000 |
| Our first small kernel | 164 to 187 |
| The sound core also empties the network port | 8 to 10 |
| **Version 1.1.0** (measured on the card before it, which has the same kernel and programs) | **5 to 9** |

It uses 86 to 89 MB of memory. The price: one of the four processor cores never rests. What that costs in heat and power hasn't been measured.

## How it went

| When | What happened |
|---|---|
| Day 1 | Research into FreeBSD, NetBSD and OpenBSD, and a first plan |
| | First test in an emulator: can FreeBSD play straight to a USB DAC? |
| | Our own small kernel plays in the emulator |
| | **First music on a real Pi**, with standard FreeBSD |
| | Our small kernel plays on the real Pi |
| | 10 minutes of music with nothing missing |
| | The DAC is unplugged twice, and the music comes back without a restart |
| | About 10 interrupts a second on the real Pi |
| Day 2 | Buffers of 5 and 4 ms work, 3 and 2 ms lose sound |
| | 6.5 minutes of music at a 5 ms buffer, nothing missing |
| | First public test version |
| | **Version 1.1.0**, the first normal one |
| | 1.1.1-beta.1, a test version with two repairs for unusual DACs. Not tried on a real Pi yet |
| | Tests of fast pausing, and of a safe way to update the card (below) |
| | **The first update over the network on a real Pi.** The card stayed in the Pi |
| | [1.2.0-beta.3](https://github.com/etaaudio/beta-os/releases/tag/v1.2.0-beta.3), the first public test version that can be updated this way |
| | **The first update from ETA Player**, to 1.2.0-beta.3 |
| | **Version 1.2.0**, a normal release: updates over the network, repairs for unusual DACs, and a shorter start. On the real Pi the same day |
| Day 3 | **Version 1.2.1**, now the normal one: USB cycles of 5 and 10 ms to choose from. The real Pi took it from ETA Player, and plays. The new cycles are only tested in the emulator |
| | 1.2.3, a test version: it can store whole songs that a coming ETA sends ahead. Only tested on computers and in the emulator |
| | 1.2.4-beta.1, a test version: the Pi's green light shows whether the DAC plays. Only tested in the emulator, which has no light |
| | 1.2.4-beta.2, a test version: the red light goes off while the green one is steady. The green light worked on a real Pi; the red one is still to be seen there |

## Tests on the real Pi

One Raspberry Pi 4 and one DAC connection, a Schiit Eitr 2, over a network cable. The tests ran on several cards made on the way to 1.1.0.

| Test | Result |
|---|---|
| 10 minutes of music, 20 ms buffer (the default) | Nothing missing, on two earlier cards |
| 6.5 minutes of music, 5 ms buffer | Nothing missing |
| 20 seconds, 4 ms buffer | Nothing missing, tried once |
| 20 seconds, 3 ms and 2 ms buffer | **Failed:** 2 and 35 gaps |
| 44.1 and 192 kHz | Both work |
| DAC unplugged while playing | The music comes back by itself |

## Longer USB cycles

A USB cycle is how much music the Pi hands to the DAC at a time. Until 1.2.0 the longest was 2 ms; 1.2.1 also takes 5 and 10 ms. Automatic is still 2 ms.

| Test, in the emulator | Result |
|---|---|
| Changing to 1, 5 and 10 ms and back to automatic while music plays | Every change worked. No gaps or wrong sound within any part |
| A minute of music at the normal settings | Nothing missing |
| A whole update over the network | passed |
| Interrupts for each processor core | **One of three failed**, passed when repeated: the emulated Pi's clock ran too slowly to count. No music was lost |

The emulator's DAC is an older, simpler type than most USB DACs, so USB cycles of 5 and 10 ms still have to be shown on a real Pi.

**On the real Pi the same morning,** at 192 kHz. A stop here is a short break, after which the music goes on by itself:

| Buffer | Sends | Version | Stops |
|---|---|---|---|
| 20 ms (the default) | 0.5 ms | 1.2.0 | **None in 45 minutes**, mostly at 44.1 kHz |
| 20 ms | 4 ms | 1.2.0 | 1 in 37 seconds |
| 10 ms | 2 ms | 1.2.0 | 1 in 19 seconds |
| 5 ms | 0.5 ms | 1.2.1 | None in 22 seconds |
| 5 ms | 0.125 ms | 1.2.1 | 2 in 22 seconds |
| 2 to 3 ms | 0.125 to 0.5 ms | 1.2.1 | 4 in 44 seconds |

These stops come from a fault in ETA on the Mac, not from the Pi: after a change of settings in the middle of a song, ETA Player slowly falls behind until the buffer is empty. So the table doesn't show
which settings are good. The default hasn't been played on 1.2.1 yet. [Details](results/README.md)

## Results of day 2

**Fast pausing.** Some short bursts of music went missing when pause and play were pressed quickly. There were two different faults:

| | What we found | Now |
|---|---|---|
| The music stayed on pause | A fault in ETA on the Mac, not in βETA OS. If play came right after pause, it was lost | Repaired in the test version [ETA 1.1.4](https://github.com/etaaudio/ETA/releases/tag/v1.1.4). Its automatic tests passed; not confirmed on the real receiver yet |
| Bursts of 0.6 seconds with 0.1 second pauses were only partly heard | **No loss found** in the Mac or in the Pi, up to where the sound goes to the DAC. What the listener heard is still unexplained | Not looked into: the DAC connection and what is behind it |

What we have ruled out for the second one:
- **The DAC muting itself in silence.** The listener heard all 10 of 10 short test notes, 0.1 seconds apart, when the stream stayed open.
- **The receiver's own rules.** With a pretend DAC, 15 of 15 bursts came through whole and in order.
- **The whole receiver, in an emulator.** 80 of 80 bursts reached the emulated DAC whole, at 48 kHz.
- **Whole notes lost inside the Mac's sender.** Without a real network, it sent every note, but left out the first 3 to 17 thousandths of a second. That is repaired in ETA 1.1.5.

Still to check: what the DAC connection and the DAC behind it do with short sounds. 

**What the Pi wrote down.** With a test version that notes every sound it hands to the DAC, on the real Pi at 192 kHz: 9 of the 9 sounds the Mac sent were there, at full length to within
4 thousandths of a second, or as long as they were played. This was over Wi-Fi; the same test over the cable hasn't been done. An earlier test that seemed to show lost notes doesn't count:
its own script stopped too early.

**How fast the music starts,** measured from the Mac:

| | Time |
|---|---|
| A new song or play after a pause, same sample rate | 0.1 to 0.3 seconds |
| From 192 to 44.1 kHz | about 0.2 seconds with 1.2.0; about 0.7 before |
| From 44.1 to 192 kHz | 0.2 to 0.3 seconds with 1.2.0; about 1.7 before |

**Updates over the network.** The Pi gets a new system over the network, saves it on the card beside the old one, checks it there, and tries it once. This is what the first one on a
real Pi 4 did:

| Step | Result |
|---|---|
| Asked while music played | Refused, and the music went on |
| Sending 9 MB from the Mac, over Wi-Fi | 27 seconds |
| Saving it and checking it on the card | 5 seconds |
| Starting again with the new version | Answered within 25 seconds, and found the DAC |

That first one was sent with a small test program. Later the same day the Pi took 1.2.0-beta.3 from ETA Player itself: [ETA 1.1.7](https://github.com/etaaudio/ETA/releases/tag/v1.1.7) has a
button for it. Not tried on a real Pi: a power cut while the new system is being saved.

**Going back to the old system, tested before that.** The card tries a new system once, and goes back to the old one if it fails.

| The new system | Emulator | Real Pi |
|---|---|---|
| Works, but nobody keeps it: the old one comes back | passed | passed |
| Crashes: the old one comes back | passed | passed |
| Works and is kept | passed | passed |
| Hangs, and the power is cut: the old one comes back | passed | passed |

Not tested yet: a power cut at the very moment the card saves which system starts next, and the card getting out of a hang by itself. In this trial, someone had to switch
the power off and on.

## What we don't know yet

- Why the music sometimes stops for 1.6 seconds, twice in one evening. 15 minutes of looking for it showed no stop ([details](results/stops-and-starts/README.md))
- Whether USB cycles of 5 and 10 ms work on a real Pi
- Whether rare gaps turn up over many hours
- How it does with other DACs, or above 192 kHz
- How warm it gets and how much power it uses

Version 1.1.0 also had a known fault: a DAC that is plugged in but doesn't respond made the receiver start again every 12 seconds. That is repaired in 1.2.0.
