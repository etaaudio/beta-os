# βETA OS: draft plan

2026-12-23. A draft: not reviewed, not approved. The facts behind it are in [research.md](../research.md).

## Why

To learn whether a BSD kernel is a better or worse base for one job: ETA in from the network cable, bit-perfect out to a USB DAC.
Lyte OS already does this with Linux. βETA OS is only worth keeping if it wins somewhere, or teaches us something Lyte OS can use.

**The strongest argument against it:** Linux already has everything we changed it for. On FreeBSD we start again, with fewer people using
it for sound on a Pi, and the clock tick may never go away.

## What it must have

From the owner: a hardened kernel, compiled into one file, loaded into memory, and what makes Lyte OS good.

| | Lyte OS today | βETA OS must reach |
|---|---|---|
| Sound | Bit-perfect at the DAC's own pace | The same, checked sample by sample |
| Interrupts, playing | 138-148 a second | Under 200 |
| 20 ms buffer, 0.5 ms sends | 0 gaps in 5 minutes | The same |
| Smallest buffer | 0.5 ms can be set; clean from about 3 to 5 ms | Measured; no goal yet |
| Sound core | One core of its own, no clock tick | The same, if FreeBSD can |
| Kernel | Clang, optimised as one piece | Clang; one piece if FreeBSD can |
| Runs from memory, never writes to the card | Yes | Yes |
| One file with everything in it | Yes, `lyte.img` | Yes |
| Programs | 2, the receiver without special rights | 2, the receiver locked in by Capsicum |
| Memory, start-up | 92 MB, 3.6 s | Measured; no goal yet |
| Pairing up to 8 senders, newest music wins | Yes | Yes, the same code |
| Buffer and figures in `eta-tui` | Yes | Yes |
| Light shows it works, restarts if it hangs | Yes | Yes |
| Builds, tests and betas by GitHub | Yes | Yes, once there is something to build |

**Not in it:** other music services, Wi-Fi, a web page, a Pi 5, any writing to the card.

## Order: the riskiest first

| Step | What | Where | Stop if |
|---|---|---|---|
| 1 | FreeBSD's own 15.1 image: does a small program play silence, then sound, straight to the DAC, following its feedback? | Real Pi, spare card | It can't be made to play |
| 2 | Count what that costs: interrupts by source, `kern.hz=100`, a busy core | Real Pi | - |
| 3 | The three changes: USB reports every 10 ms, a silent network port, no tick on the sound core | Emulator for the tick, then real Pi | Still over 200 a second after all three |
| 4 | Our own small kernel: one file, in memory, hardened, started without U-Boot if that works | Emulator, then real Pi | - |
| 5 | Lyte OS's receiver on it, with the shared USB module, and a new starter | Pretend DAC, then real Pi | - |
| 6 | The same measurements as Lyte OS, side by side | Real Pi, same DAC and cable | - |
| 7 | One-piece optimising, core parking, heat | Real Pi | - |

Stopping is a result: write down why, and keep the repository as a record.

Step 1 comes before any kernel work because it costs least and decides most.

## Ways it could go wrong

- **The clock tick.** Linux had a setting for it and still needed a patch of ours. FreeBSD has no such setting. It may touch how time is kept.
- **The network driver.** Without changes, music at 0.5 ms sends could mean up to 2,000 interrupts a second.
- **Less tested hardware.** We found no report of a USB DAC on a Pi 4 with FreeBSD, good or bad.
- **Three systems to keep up.** Lyte OS and ODE come first. βETA OS joins the automatic updates only after step 6.

## What only the real Pi can prove

The DAC, gaps, interrupts, heat and start-up time. An emulator shows that it starts, that the receiver follows ETA's rules, and
whether the clock tick stops.

## Open for the owner

After step 6: keep it as a third receiver, take its lessons into Lyte OS, or stop.
