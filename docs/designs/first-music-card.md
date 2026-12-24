# The first βETA OS card that plays music

2026-12-23. **Done:** approved, built, and playing on a real Pi 4 the same evening ([results](../results/README.md)). The text below is the plan as it was written. It waited for the owner's yes. The owner's words: "skip the test tone, give me the one with the latest ode and lyte updates".

**Done when** a Pi 4 with this card shows up in ETA as "Beta-OS", pairs by itself, and plays ETA from the network cable to the USB DAC with a 20 ms
buffer and sends of 0.5 ms, nothing missing in 10 minutes.

**The strongest argument against it:** nothing of βETA OS has run on a Pi. If this card stays silent, it is harder to say why than with the tone card.
So it notes what it does in `RESULTS.TXT` on the card, step by step, and plays the first run with the volume down.

## The shortest way: Lyte OS's receiver

| | Lyte OS's | eta-receiver |
|---|---|---|
| Size | about 1,200 lines | several times that |
| ETA's rules | `rx/eta.c`: no Linux in it, taken as it is | mixed with Linux's sound system and settings |
| Network | ordinary UDP, 89 lines | also raw network access, which works differently on FreeBSD |

| Part | Where it comes from |
|---|---|
| ETA's rules, pairing up to 8, newest music wins, a new stream after 50 ms behind | Lyte OS's `rx/eta.c`, linked, not copied |
| USB | `eta-usb` and the transfers of `usbtest/usbplay.c`; Lyte OS's way of telling what is playing |
| Network | new, small: FreeBSD's own UDP |
| First program | new, small: starts the receiver, starts it again if it stops or hangs, feeds the watchdog, counts interrupts and memory for ETA |
| Restart after a lost DAC | Lyte OS's rule: 9 s after the loss, only if USB itself has stopped, never twice within 9 s |
| Buffers from 10 to 500 ms, so Smooth's 300 ms too | in `rx/eta.c` already |
| ODE's replug fixes | not needed: they are about Linux's permissions. The first program hands the DAC over each time |
| Kernel | ours, with both changes, and FreeBSD's drivers for the network port and the SD card |

**The network port:** FreeBSD takes an interrupt with nearly every packet, up to 2,000 a second at this setting. A few lines tell the chip to report packets
in groups instead, 8 ms at most: about 125 a second. It can be switched off in a text file on the card. The sound core emptying the port itself comes later.

## Left out of the first card

Buffers under 10 ms, native DSD, other sources, the green light, hardening (the receiver still gives up its rights), and Wi-Fi.

## What could stop it

| What | How likely | What we'd do |
|---|---|---|
| Our kernel doesn't start on a real Pi | Possible: never tried | FreeBSD's standard kernel in its place, with more interrupts |
| The network port loses packets, or grouping doesn't work | Possible: the emulator doesn't have this port | Grouping off |
| USB on the real chip with a real DAC, 8,000 packets a second | The largest unknown | Our USB change off |
| Holding one core busy all the time upsets the rest | Less likely: runs in the emulator | The clock change off |
| Over 200 interrupts a second | Likely on the first card: about 125 of the network alone | The sound core empties the port |

## Before the owner gets it

In an emulator on GitHub: ETA's own Linux sender plays to it over a network, and the recorded sound is compared with what was sent, sample by sample. Then the DAC
is unplugged for 3 and for 30 seconds, and the sender is stopped for a while. The kernel with FreeBSD's fault checks runs the same.

Not shown by that: the Pi's network port, a real DAC and its feedback, any rate but 48 kHz, and interrupts of USB.
