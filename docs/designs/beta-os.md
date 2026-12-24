# βETA OS: draft plan

2026-12-23. A draft: not approved. The facts behind it are in [research.md](../research.md).

**Overtaken, 2026-12-24.** Kept as the plan was written; numbers and "not yet" in it are of that day. Steps 1 to 6 have run on a real Pi 4 in some form, except the
full hardening and starting without U-Boot. The goal of under 200 interrupts a second is met with 5 to 9. Where it stands: [README](../../README.md).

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

## Proposal for steps 3 and 4, second version (2026-12-23)

**Status:** changes 1 and 2 are built (`kernel/0001-*.patch`, `0002-*.patch`; the owner's go-ahead, 2026-12-23: "tests in emulation are good enough"):
11 to 14 a second without USB in the emulator, from about 493 ([results](../results/README.md)). Change 3 waits for a Pi, and the network port's own collecting comes
first (`docs/research.md`, ZeeFlow). Where this text and the patches differ, the patches hold: a cushion of 6 pieces of 4 ms, interrupts again when nobody has collected for 50 ms.

The first version was reviewed and was not ready: it left out up to 250 a second for the DAC's
feedback, its network step brought the clock back, and larger pieces with fewer USB interrupts could overflow the USB chip's list of finished work.

**The idea:** the sound core never sleeps, so it needs nobody to wake it and nobody to work for it. It does its own USB work, its clock stops, and it
empties the network port itself. The first of these comes from Lyte OS's quiet test, which has not run on a Pi yet.

Today, measured in the emulator with all USB work on core 0: 485 a second without USB (clock 233, signals between cores 252).

| | Change | Saves, calculated | Proof |
|---|---|---|---|
| 1 | The sound core hands over and collects its own USB transfers | all signals (250, more with a real DAC's feedback) and nearly all USB interrupts | signals: emulator. USB: only the Pi |
| 2 | No clock on the sound core, but once a second | about 230 | emulator |
| 3 | The sound core empties the network port | up to 2,000 at sends of 0.5 ms | only the Pi |

What is left, a guess: 10 to 50 a second, nearly all of it core 0's clock while it rests (11 to 42 was measured with a sleeping player).
Built and measured one at a time, in this order. Each has a switch, so one kernel can run with and without it.

### 1. The sound core does its own USB work (about 40 lines)

Now, every transfer is handed to FreeBSD's USB thread, which sleeps on core 0 and has to be woken: `usbd_transfer_start` always defers
(`usb_transfer.c:1970`), and so does every finished transfer (`usbd_callback_ss_done_defer`). But `usbd_callback_wrapper` runs the work on the spot
when the caller holds the transfer's lock, and the two calls a player makes (`USB_FS_START`, `USB_FS_COMPLETE`) hold that lock or can.

- A mark on a transfer, "its owner collects". Set in `USB_FS_OPEN` for isochronous endpoints only, when the switch (a sysctl) is on.
- `USB_FS_START` on a marked transfer: run its queue in place, not through the thread.
- `USB_FS_COMPLETE` with nothing ready: read the chip's list (`xfer_poll`, which exists), at most once a millisecond, then run the marked queues in place.
- A finished marked transfer is put in its queue without waking the thread, whichever core found it.
- The chip is told not to interrupt for marked transfers: BEI on every one of their TRBs that asks for a report, the link ones too (`xhci.c`, two places).
- Stopping or closing clears the mark first, and wakes the thread if anything is still in the queue. Otherwise closing could wait forever.
- Not `usbd_transfer_poll`, which does nearly all of this: it marks the USB threads as awake when they aren't, so unplugging could go unnoticed.

The list holds 232 reports. At 8,000 packets a second with two reports each, plus feedback, it fills in about 10 ms if nobody collects. Collected every
millisecond, it holds about 25. A player away for 10 ms has a gap anyway; what the chip does when the list is full has to be tried.
Unplugging and errors interrupt as before. Pieces can stay at 4 ms: their size no longer costs interrupts.

### 2. No clock on the sound core (about 20 lines)

- `getnextcpuevent` (`kern_clocksource.c`): a core with the switch on is treated as a resting one is today, with one turn a second.
- `callout_when` (`kern_timeout.c`) uses the real time there, not the time of the last tick, which can be a second old.
- On that core: running time is counted up to a second late, and threads of equal priority may wait that long. Only the player belongs there.
- Any core's tick winds the clock. It goes wrong only if **all** cores miss their turns for 79 seconds on a Pi.

Tests, minutes each, in the emulator:
- The counter cut to 27 bits, so that it wraps in about two seconds: the clock must agree with the raw counter for two minutes.
- Sleeps of 0.2, 0.5 and 2 s on the sound core must not return early.
- All cores' ticks stopped once: the first test must then fail, or it proves nothing.

### 3. The sound core empties the network port (about 30 lines, in `if_genet.c`)

The player calls the driver's own receive routine (`gen_rxintr`) twice a millisecond, with the port's receive interrupt off. If nobody has called for
50 ms, the interrupt comes back on. The emulator doesn't have this port. If it fails: the chip can group packets itself, as Linux's driver sets it to.

### Without touching FreeBSD: a player that sleeps, on core 0

Being measured now. It is the way back if 1 or 2 fails. Not the aim: the owner wants direct mode never to sleep, and sound would share its core with all
else.

### After that

Hardening, each part tried by a program that attempts the forbidden thing: memory cleared (`INIT_ALL=zero`), no memory both writable and runnable
(`kern.elf64.allow_wx=0`), `securelevel` 1, the receiver locked in by Capsicum with a connected socket handed to it. Then the start on a Pi, straight from
its own start-up software; if that fails, by U-Boot.

**Better means:** fewer interrupts in total, and at the safe preset (20 ms buffer, sends of 0.5 ms) no gaps, as without the change.

**Stop if** 2 can't be made to keep time, or the Pi is still over 200 after all three.

## What Lyte OS showed on a real Pi 4 (2026-12-23)

The same idea, on Linux: [its measurements](https://github.com/etaaudio/lyte-os/blob/main/README.md). It is a different kernel, so this says what to expect here, not what we have.

| Tried there | Result | For βETA OS |
|---|---|---|
| The sound core collects USB's reports | 142 interrupts a second became 41-42; USB from 100 to 0; nothing missing in 10 minutes | Change 1 is the right one to do first |
| The network chip kept quiet for 500 ms, not 50 | No change | Don't spend time on that limit |
| DAC unplugged for 3 seconds | Came back | Test 2 checks it |
| DAC unplugged for longer | The receiver hung, then the Pi restarted. Why isn't known | Test 2 checks 30 seconds, before there is a receiver |

A suspicion for the last one: collecting waits for transfers that never finish. Here, stopping a transfer hands it back to FreeBSD's own USB thread first.

**Rules for the receiver (step 5):**

- A sender that stays more than 50 ms behind: end the stream, so that ETA starts a new one.
- A lost DAC may restart the Pi. The owner: "a restart is ok on an embeded device". About 9 seconds after the loss, never twice within
  9 seconds, and not if the DAC is back and works.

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
