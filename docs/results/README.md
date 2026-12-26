# What we tried, and what came out

Everything goes here as it happens, newest first: what worked, what failed, and what we got wrong. Raw output lies next to this file.
A failure stays in the list after it is fixed, and older entries keep the numbers of their day: the newest are at the top,
and the [Advanced page](../ADVANCED.md#where-it-stands) says where it stands. Each entry says where it ran; an emulator proves nothing about a real DAC.

## What counts as success

The safe preset: 20 ms waiting for the DAC, as in Lyte OS's best tested setting (20 ms buffer, 0.5 ms sends). Test 1 plays it first, with
the tone. The other settings are there to learn from and some will fail. It was added after the runs below,
which had 16 or 32 ms.

## The red light off while the green one is steady

Asked for after 1.2.4-beta.1 ran on a real Pi, where the green light worked. The first program finds the red light by its name in the Pi's device tree, `PWR_LED_OFF`, because
the same chip switches the SD card's voltage. It writes only when the green light changes between steady and blinking, so never while music simply plays. Not found or refused: the music goes on.

**Checked so far with a pretend Pi only:** the right pin, off and on again, one write a change, no chip, a chip that refuses, another computer. **The red light itself is for the real Pi.**

## The green light: virtual tests

The Pi's green light now does what Lyte OS's does: steady when the DAC takes sound, fast blinking otherwise. The first program sets pin 42 (lit when high, from the Pi's own
device tree) through FreeBSD's `gpioc`, which the kernel already had. FreeBSD's `gpioled` was left out: by the same device tree it would have turned the red light off.
**No emulator showed a light. Whether pin 42 lights up is for the real Pi.** 

**On GitHub** (run 51954776553) everything passed the first time: all 12 parts of the music test on both kernels, and an update over the network. Interrupts in the usual layout,
playing: 1021 and 1022 a second in all, 5.7 and 5.9 on core 1; 1.2.3 had 1019 and 1022, 5.2 and 5.7. Nearly all are the emulated DAC's.

**Before that, in an emulator (QEMU 8.2) on a Mac:**

| Test | Result |
|---|---|
| Starting, DAC working, DAC pulled for 3 and 30 s | right each time: blinking, steady, blinking, steady |
| No SD card, so a failed check, with a working DAC | right: it kept blinking |
| The usual music test, kernels MUSIC and MUSICCHECK | **2 of 12 parts failed on both, twice each:** the minute of music and the USB blocks |
| Those two parts, twice each, with the old first program and the new one | old: 3 of 4 failed, new: 4 of 4. The emulated computer stood still for up to 0.6 s |
| 76 s of music, four times each | old: 1 whole, new: 2 whole; the others had gaps, or the emulator was too slow to count |
| Clock interrupts a second while it played, core 1, where the first program runs | old: 2.7 and 3.0, new: 2.5 and 2.6 |
| The same on core 0, ten starts each without music | old: 5 to 18, new: 5 to 21, about 12 and 10 on average |

- **Not from the light, and not explained:** in two of the new program's music runs on the Mac core 0's clock stood near 30 a second, and once on GitHub at 53. Older versions
  did it too, now and then: 61 with 1.2.2, 50 on main the same day, 32 to 37 before that. On GitHub the sound was whole; one of the two runs on the Mac had gaps. To be looked at on the real Pi.
- **Our mistake:** the first try ran both kernels' tests at once, on one network port, and with QEMU 10, where MUSICCHECK stops in FreeBSD's SD card driver before our program starts.
- The emulated Pi 4 printed nothing, as before.
- When a stream starts or the USB blocks change, the DAC starts again and the light blinks for about 2 s.

## 1.2.3 on the real Pi

Raspberry Pi 4, Schiit Eitr 2, a Mac with ETA 1.2.5 over the cable. **The new part, storing whole songs, hasn't run here yet:** it needs a newer ETA.

- **The update went through,** from 1.2.2 with the file dropped on ETA Player: 33 s from start to finish, 21 of them until the Pi was back.
- **It plays.** 192 kHz with a 500 ms buffer, 4 ms sends and 10 ms USB blocks, 89 s of one song: 0 gaps, 0 late packets, 0 underruns on the Pi. 15 interrupts a second, 88 MB.
- **First time 10 ms USB blocks played on a real Pi.** 89 s is short; hours are still to come.
- **Explained: the stops 2 s after a skip to another song** (3 of 15 skips with 1.2.2, 2 of 3 here). The fault was in ETA on the Mac. It waits for the old stream to close and looks every 2 ms; the Pi closes and opens within 1 ms.
  ETA missed that, sent nothing for 2 s, and the Pi closed the stream, as it should. With ETA's real code and Lyte OS's receiver code on one Mac: 31 silences in 220 skips, and 0 in 330 with the new way of waiting. It comes with the ETA after 1.2.6.

## Songs sent ahead: virtual tests

ETA Player's fourth play mode sends whole songs ahead, and the receiver plays on without a network ([design](https://github.com/etaaudio/ETA/blob/main/docs/designs/songs_ahead.md)). βETA OS takes this from Lyte OS's
receiver, and gives songs all free memory but 100 MB. **Nothing here ran on the real Pi, with a real DAC or a real network.**

| Test | Where | Result |
|---|---|---|
| 30 s of music, 2 % of packets lost | βETA OS in an emulator on GitHub | passed |
| 30 s of music, no network for 15 s | the same | passed |
| All of the memory filled with a song, then given back | the same | passed |
| Whole; 5 % of packets lost; 3.5 s without a network; the cable out for 2 s | Lyte OS's receiver on Linux, every sample checked | nothing wrong, nothing missing |
| Ten scenes: pause, next, jump, restart, other formats, songs larger than the memory | the Mac's own sending code with Lyte OS's receiver code, two programs on one Mac | passed |
| From the button to music | the same | 0.14 to 0.21 s |
| Between songs of different formats | the same | about 0.2 s |

**What the ten scenes found**

- **About 0.1 s of music played twice after a pause.** While the receiver fades out it can't yet say where it stopped, and the Mac took an older place. Now the Mac waits for the answer.
- **2 s of silence between songs of different formats,** also in released versions of ETA. The Mac missed an answer that came too fast.

**Our own mistakes**

- One memory check failed on GitHub because other programs there used 32 MB meanwhile. It allows for that now.
- One scene lost messages on purpose and still wanted music within 0.6 s of the button. It failed now and then, with nothing wrong. The buttons are timed without losses now.
- With many tests at once the Mac was too busy to keep its pretend DAC filled. All the music was there, but it took up to 0.4 s longer.

## A whole song at once over Wi-Fi

Step 0 of ETA's [design for sending songs ahead](https://github.com/etaaudio/ETA/blob/main/docs/designs/songs_ahead.md): does Wi-Fi carry it, and is it needed?
Same Pi, Mac and Wi-Fi as below. A [test program](wifi/burst.py) sends 192 kHz music without a break at a multiple of playing speed; the Pi counts and drops it, and plays
silence beside it (44.1 kHz, 500 ms buffer, 4 ms sends). Raw: [first](wifi/whole-song-1.txt), [second round](wifi/whole-song-2.txt).

| Speed | Mbit/s | Seconds | Packets | Lost | The silence beside it |
|---|---|---|---|---|---|
| 1 | 12 | 60 | 64,715 | 0 | no gaps |
| 2 | 25 | 60 | 129,437 | 0 | no gaps |
| 3 | 37 | 40 | 129,428 | 0 | no gaps |
| 4, first | 49 | 20.5 | not known | not known | the stream ended |
| 4, second | 49 | 21.8 | 85,644 | 36 | the stream ended |
| 4, third | 49 | 40 | 172,575 | 0 | no gaps |
| 8 | 98 | 30, then rest | 258,876 | 0 | no gaps |

- **The Wi-Fi carries a song at 8 times its speed** without a lost packet, on a Mac that was busy building programs.
- **The second stop came from the Mac, not from the Wi-Fi:** the test program itself stood still for 1.7 s, over three times what the buffer holds. The first stop was at nearly the same moment (20 s) and
  probably the same, but the program didn't record that yet. Why it stood still is not known. ETA's own sender runs at a higher priority and wasn't tested here.
- **The Wi-Fi never made a pause over 0.25 s** by itself in the second round. So it gives no reason to store whole songs; a Mac that stands still, or Wi-Fi that is really gone, would be one.
- **Weak points:** under 5 minutes in all, one evening, a strong signal. Nothing was stored on the Pi: its memory and its network queue under a real receiver of songs are still open.

## From the Mac over Wi-Fi

Real Pi 4 (βETA OS 1.2.2) on a network cable, ETA 1.2.4 and 1.2.5 on a Mac on 5 GHz Wi-Fi with a strong signal (-53 dBm), pure silence, one minute each ([raw](wifi)).

| Buffer | Sends | Music | Gaps | |
|---|---|---|---|---|
| 200 ms | 4 ms | 192 kHz | 0 | buffer down to 43 ms |
| 200 ms | 4 ms | 44.1 kHz | 0 | buffer down to 108 ms |
| 200 ms | 2 ms | 192 kHz | 1 | |
| 500 ms | 1 ms | 192 kHz | 0 | buffer down to 168 ms |
| 500 ms | 4 ms | 192 kHz | 0 | buffer down to 206 ms |
| 20 ms | 0.5 ms | 44.1 kHz | 2 | 48 packets late |

- **ETA's default on Wi-Fi becomes 200 ms with 4 ms sends.** The cable keeps 20 ms with 0.5 ms.
- **Not a planned test:** 500 ms with 1 ms sends had 20 gaps in 65 s at 192 kHz while the Mac was busy building; with 4 ms sends there were none in 540 s (the raw line says -20: the counter had started again). 200 ms with 2 ms sends had none in 563 s at 44.1 kHz, so the case for 4 ms rests on one gap at 192 kHz. The minute above didn't repeat the 20 gaps.
- **Our own mistake:** the first round ran while other music played, and changed its settings. It now waits for a quiet minute and gives up when something plays.
- **Weak points:** one minute each, no repeats, one Mac in one room. The Mac was busy in some of the rounds.

## A song that goes on after a restart, on the real Pi

Read from ETA's log afterwards, not a planned test. The real Pi with βETA OS, ETA 1.2 on a Mac, 20 ms buffer, 0.5 ms sends, 192 kHz.

- **The repair of the stops in the middle of a song holds here.** A stream had to be opened anew in a song. It then played for 360 s without a stop. With the old fault (below) there was one about every 37 s.
  That is one case; it wasn't repeated.
- **Not explained:** that stop itself, 2.0 s after a skip to the next song, and one 0.3 s after a song was started. No setting was changed just before either.
  The other 7 stops in 83 minutes came within 0.4 s of a change of buffer or USB block, which closes the stream on purpose.

## ETA's shared code on FreeBSD, in the emulator only

[eta-protocol](https://github.com/etaaudio/eta-protocol)'s own unit tests (a95d0f1), on FreeBSD 15.1 on a PC processor, with the address and undefined-behaviour checks ([output](shared-code-on-freebsd/output.txt)).

- **Failed first** ([run](https://github.com/etaaudio/beta-os/actions/runs/51883566454)): `common/eta_conf.c` doesn't compile. It sets `_POSIX_C_SOURCE`, and FreeBSD then hides `getentropy`. βETA OS doesn't use this file, so no card was affected.
- **All passed** with that setting left out on FreeBSD ([run](https://github.com/etaaudio/beta-os/actions/runs/51883739087)), the update file's code among them. The change isn't in eta-protocol yet.

## Buffers under 5 ms on a direct cable, by send cycle

Real Pi 4 (βETA OS 1.2.2), ETA 1.2.1 on a Mac, one cable between them, 44.1 kHz, pure silence, USB cycle on automatic, one minute each ([raw](direct-cable)).
Counted gaps by buffer (down) and send cycle (across); "-": the sends don't fit.

| | 2 ms | 1 ms | 0.5 ms | 0.25 ms | 0.125 ms |
|---|---|---|---|---|---|
| 4 ms | 1 | 0 | 11 | 0 | 0 |
| 3 ms | - | 2 | 14 | 0 | 0 |
| 2 ms | - | 3,957 | 34 | 0 | 0 |
| 1.5 ms | - | - | 21,903 | 9 | 0 |
| 1 ms | - | - | 53,112 | 75,260 | 42,850 |
| 0.75 ms | - | - | - | 45,940 | 68,113 |
| 0.5 ms | - | - | - | 85,002 | 95,448 |

- **1 ms and below failed at every send cycle,** with 1 to 17 restarts in the minute.
- **2 to 4 ms had no gaps with sends of 0.25 or 0.125 ms.** With 0.5 ms all three had some.
- At 0.5 ms sends: 20, 10 and 5 ms had none, 6 ms had one. That one is not explained.
- **Weak points:** one minute each and no repeats. 2 to 4 ms with 0.5 ms sends ran in the first round, most others in the second, so something else on the Mac could have added to those.
  No other sample rate was played, and there was no matching round through the switch, so this doesn't show what the direct cable changes.
- The first try at a round, through the switch, was stopped within its first minute and gave no numbers.

## Playing in sync, on computers only

ETA's own Linux sender to two copies of the receiver, pretend DACs 100 ppm apart ([run](https://github.com/etaaudio/lyte-os/actions/runs/51834110558), middle of about 160 samples a round):

| Buffers | Rate | Apart |
|---|---|---|
| 20 and 20 ms | 48 kHz | 8 us |
| 20 and 40 ms | 48 kHz | 12 us |
| 40 and 20 ms | 96 kHz | 9 us |

- **Our own mistake, found on a busy Mac:** the first version took late packets for its own playing being off, and made 500 to 1,400 corrections in 12 s where 55 to 110 were due. It now leaves out a reading over 0.5 ms off, unless that lasts 0.2 s.
- The first test build failed: the update patch no longer fitted the receiver's code.
- **Not shown:** a real Pi, or real DACs.

## The first music from 1.2.1 on the real Pi, and small buffers that stop

Read from ETA's log afterwards, not a planned test. ETA 1.1.12, Schiit Eitr 2, 192 kHz/32 bit unless noted. The update from ETA Player took 34 s.
A stop is "receiver is IDLE but we are streaming": the receiver closed the stream and ETA opened a new one. Stops within 0.3 s of a change of buffer or USB block are left out, as those close it on purpose.

| Version | Buffer | Sends | Played | Stops |
|---|---|---|---|---|
| 1.2.1 | 5 ms | 0.5 ms | 22 s | 0 |
| 1.2.1 | 5 ms | 0.125 ms | 22 s | 2 |
| 1.2.1 | 3 ms | 0.5 ms | 12 s | 0 |
| 1.2.1 | 3 ms | 0.125 ms | 8 s | 1 |
| 1.2.1 | 2 ms | 0.5 ms | 10 s | 1 |
| 1.2.1 | 2 ms | 0.25 ms | 11 s | 2 |
| 1.2.1 | 2 ms | 0.125 ms | 3 s | 0 |
| 1.2.0 | 20 ms | 0.5 ms | 2,744 s, mostly 44.1 kHz | 0 |
| 1.2.0 | 20 ms | 4 ms | 37 s | 1 |
| 1.2.0 | 10 ms | 2 ms | 19 s | 1 |
| 1.2.0 | 5 ms | 1 ms | 30 s | 2 |
| 1.2.0 | 3 ms | 0.125 ms | 11 s | 1 |
| 1.2.0 | 1 ms | 0.125 ms | 11 s | 2 |
| 1.2.0 | 0.75 ms | 0.125 ms | 3 s | 1 |

- **Why, found the same day: a fault in ETA on the Mac, not in βETA OS.** When ETA Player's stream is opened anew in the middle of a song, ETA skips to the right place, but its clock control counts that skip
  as sound still waiting in the buffer. So it slows down, by 20 ppm a second, to its limit of -500 ppm, and keeps that for the next stream. The music falls behind until the buffer is used up. When every packet
  has been late for 50 ms the receiver ends the stream (`LOST_MS` in `rx/eta.c`), ETA opens a new one in the middle of the song, and it starts over.
- **How well that fits:** [the same rule replayed over the log's times](stops-mid-song/predicted.txt) accounts for all 14 stops. The 8 that began at the limit came within 0.9 s of the prediction, for example 37.1 s
  predicted and 36.9 s seen at 20 ms. The other 6 are up to 2.4 s off. No reopened stream went on more than 2 s past its predicted stop. Reproduced the same day in ETA's own code: after such a
  reopening it took a level of 20 ms for 1,010 ms, and ETA on that Mac showed -500 ppm. The fault is in ETA Player on the Mac since ETA 1.1.5. The repair
  ([eta-sender 34](https://github.com/etaaudio/eta-sender/pull/34)) reads 20.3 ms in the same test. It came out in ETA 1.1.13 the same day, and [a reopened song played on](#a-song-that-goes-on-after-a-restart-on-the-real-pi) on the real Pi.
- **What it means:** the first change of a setting or dropout in a song sets it off, at 20 ms too, there with a stop about every 37 s until the next song. Music from other Mac apps isn't affected. The table above
  says nothing about which settings are good.
- **Our mistake:** the first version of this entry blamed one small delay. In [a simulation of the receiver](stops-mid-song/stops.txt) single hold-ups of up to 40 ms never end a stream; only packets that stay late do.
- **Not new in 1.2.1,** as far as runs this short can show. The safe preset hasn't been played on 1.2.1 yet, nor have USB blocks of 5 and 10 ms on a real Pi.
- **One other stop has a cause:** "no STATUS for 500 ms; last packet 1218 ms ago". The network cable was being plugged in; ETA saw the adapter 0.9 s later. The two stops of 1.6 s stay unexplained.
- **"It doesn't play":** ETA on the Mac was in Standby for 11 minutes, so nothing was sent. Not a fault of the Pi.

## 1.2.1, USB blocks of 5 and 10 ms, in the emulator only

[Music and cores](https://github.com/etaaudio/beta-os/actions/runs/51806325783), [update](https://github.com/etaaudio/beta-os/actions/runs/51805134913), [release](https://github.com/etaaudio/beta-os/actions/runs/51806325837);
the test lines are [here](usb-5-and-10-ms/lines.txt). These blocks haven't been on a real Pi yet.

- **Passed:** 1, 5 and 10 ms, then automatic (2 ms), changed while music played, with the normal kernel and the one with fault checks. Each change starts the DAC once; 0 wrong frames, 0 jumps and
  0 silent frames within each of the five parts. 0.125 ms was refused, as it has to be with this DAC, and the music went on. A minute at 20 ms: 0 gaps.
- **Passed:** the update test, on cdad099. The release commit after it changes the version, the notes and the music test.
- **Failed, then passed:** "ODE layout, again" stopped with "only 3 counts" where it needs 4. The emulated Pi ran slower than real time: the sender's clock correction stood at -500 ppm and the
  buffer had grown to 138.6 ms instead of 20. Still 0 gaps, 0 late, 0 underruns. The same layout passed beside it, and the repeat passed with 23.5 ms and -124.5 ppm, so that one wasn't quite on time either.
- **Failed, repaired before the release:** the first build ([music](https://github.com/etaaudio/beta-os/actions/runs/51803996845), [update](https://github.com/etaaudio/beta-os/actions/runs/51803996857)).
  eta-protocol now has the update's message numbers itself, so our own copy and patch of them clashed. They are gone.
- **Not shown:** a DAC that takes a packet every 0.125 ms gets 80 packets in a block of 10 ms; the emulator's takes one a millisecond, so 10. Only a real Pi can show that.

## 1.2.0 on the real Pi: the shorter start works, and two stops are unexplained

A change of rate now takes 0.2 to 0.3 s, before up to 1.7 s. Two stops of 1.6 s in music before that didn't come back in 15 minutes of nearly silent streaming, with the Mac busy and
quiet. The cause is open. [Details](stops-and-starts/).

## 1.2.0-beta.4, a shorter start after a change of rate

The Pi was silent for more than 500 ms while it switched the DAC, so the Mac gave up and started over. FreeBSD waited 20 ms for each of 20 USB transfers; now 3 ms, and STATUS goes on
meanwhile. In a simulation: from about 1.5 s to 0.13 to 0.18 s if the DAC settles within 60 ms, 0.49 s if it takes 390 ms. In the emulator music and updates still pass
([music](https://github.com/etaaudio/beta-os/actions/runs/51701188053), [update](https://github.com/etaaudio/beta-os/actions/runs/51701188045)); its DAC has one rate, so it can't show the
gain. This is the code of 1.2.0; the entry above has it on a real Pi.

## The first update from ETA Player

The real Pi went from 1.2.0-beta.2 to 1.2.0-beta.3 with ETA 1.1.7's own update window, and plays. This is the first time 1.2.0-beta.3 runs on a real Pi: 7 interrupts a second,
87 MB of memory.

## 1.2.0-beta.3, a whole update in the emulator

All passed: an older system, a wrong signature and a damaged system refused; the power cut while it was written; going back when nobody keeps it; keeping it, also after a power cut.
Both systems on the card were whole afterwards ([run](https://github.com/etaaudio/beta-os/actions/runs/51692491663)). The emulator's SD card needs writes of 64 KB at most for this.

## The first update over the network on a real Pi

1.2.0-beta.1 took 1.2.0-beta.2 over Wi-Fi: 26.6 s to send, 5.1 s to write and check on the card, 25 s until the new one answered. [Details](update-live/).

## The real Pi writes down its sounds: 9 of 9

1.2.0-beta.2 with `-DSOUNDS`, ETA 1.1.4, 192 kHz/24 bit, over Wi-Fi, 0 gaps. Notes of 300, 350, 400 and 450 ms: 296, 350, 400 and 450 ms handed to USB. One tone cut by play for 0.6 s
and pause for 0.1 s: 725, 603, 607, 610 and 604 ms. A fifth note never left the Mac, by the test script's own fault. No loss found in the Mac's sender or up to the Pi's USB output.
Not covered: the same over the cable, the USB converter and the DAC behind it. Our earlier test with pauses that seemed to lose notes is not valid: its script trusted a position that
is wrong for a moment around a pause, and could stop before the last note. A listener's report of missing bursts in a song stands, unexplained.

## Short bursts, twice looked for, not found

Some 0.6 s notes seemed to go missing on the real Pi. The receiver's rules pass 15 of 15 with a pretend DAC ([details](short-bursts/)), and the whole receiver passes 80 of
80 in the emulator ([details](short-bursts-emulator/)). The cause is still open.

## Try a system once, and go back

All four steps passed, in the emulator and on the real Pi. [Details](try-once/).

## 1.1.1-beta.1, two repairs that came with 1.2.0

The silent DAC (next entry), and DACs that report their speed in another scale: eta-usb b8e4be1. A DAC that counts in 10.14, or per millisecond, was never followed, so it would run
dry or over after a while. eta-usb's own test covers that with a pretend DAC. QEMU's DAC reports no speed, so the card tests don't show it. No real DAC like that was tried.

The published card (ca013131) in GitHub's Card test, run 51658864723, in QEMU: plays after 12 of 12 power cuts; starts without a DAC; a DAC plugged in plays after 1.2 to 4.8 s; the
cable out for 5 s: no complaint. Not on a real Pi.

## A DAC that is plugged in but silent

The receiver was stopped every 12 s and forgot its senders. Mended, shown with a pretend DAC only. [Details](silent-dac/).

## The published card, treated roughly

In the emulator only, the exact file of 0.1.0-beta.1 (`kernel/card-test.py`, [run 51650906330](https://github.com/etaaudio/beta-os/actions/runs/51650906330)):
- **Power cut:** 4 cards, each cut at a random moment and started again 3 times. All 12 starts played, and nothing on the cards had changed but `RESULTS.TXT`. They are marked as
  "not properly unmounted", so a computer may offer to check the card.
- **Started without a DAC:** 40 s without a restart or complaint, then it played 5 s after plugging in. Out for 3 and 20 s: back in 4 to 5 s. Cable out for 5 s: no complaint.
- **Not shown:** a real SD card losing power in the middle of a write.
- Tried on a Mac first: the emulator was too slow there, as the Mac was busy. Those runs say nothing about the card.

## Interrupts under ZeeFlow's conditions

Real Pi, buffer 300 ms, up to 7,681 packets a second: 5 to 7 a second. ZeeFlow's authors give 226 at 705.6 kHz. [Details](zeeflow-conditions/).

## Fast mode, buffers under 10 ms

On the real Pi, 20 s each: 20, 10, 5 and 4 ms clean, 3 ms had 2 gaps, 2 ms 35. The DAC never ran dry. 6 to 9 interrupts a second. Music at 5 ms: 6.5 minutes, 0 gaps.
[Details](fast-mode/).

## Music7 on the real Pi

Seven short tests, all clean, at 20 and 10 ms, also with the 0.25 and 0.125 ms USB blocks that failed before. 7 to 25 interrupts a second,
1 of them on the sound core, 86 to 89 MB. [Details](music7-real-pi/).

## Compilers, and interrupts by core

Both in the emulator or on GitHub's machines: [compilers](compilers/), [cores](cores/).

## The music card, the first real Pi, and the network collected

[Music card](music-card/), [first real Pi](first-real-pi/), [network collected](network-collected/).

## The sound core does its own USB work, and its clock stops

Our first changes to FreeBSD itself (`kernel/0001-*.patch`, `0002-*.patch`), each with a switch. The same never sleeping player each time, 5 pieces
of 4 ms, on its own core. Emulator on GitHub, silence, 10 s, four runs each. Interrupts a second **without USB**: the emulator always makes 1,000 of
those, also when the chip is told not to. [Raw](quiet-kernel/).

| | First version | Corrected after review | Clean |
|---|---|---|---|
| As it was | 487-490 | 491-495 | 8 of 8 |
| Collects its own USB | 235-239 | 240-242 | 8 of 8 |
| No clock on its core | 261-262 | 262-268 | 8 of 8 |
| **Both** | **9-11** | **11-14** | 8 of 8 |

What we got wrong on the way:
- **The clock broken on purpose passed its check** (`WRAPBAD`), twice. So "CLOCK RIGHT" in those files proved nothing. In the third
  build nobody winds the clock during the check: it said CLOCK WRONG, 60 s off. Both good kernels said CLOCK RIGHT, at most 0.5 ms off in 60 s,
  one of them with a counter that starts over every 0.13 s.
- **Two of 12 runs with a player that pauses for 12 ms said NOT CLEAN.** The test's fault: the last pause began as the run ended, and pieces that had
  finished meanwhile weren't counted (they add up to 10.012 s of a 10 s run). The test no longer pauses at the end.
  Run again (`fourth-*`): on two of GitHub's machines all 40 runs were clean, the 8 with a pause too.
- **On the third machine 13 of 20 runs had gaps**, 3 of the 4 with both switches off among them, and even its clock check was the least even (2.5 ms).
  The same code was clean on the other two, so a busy machine is the likely cause, not proven. Its interrupts were as low as the others'.
  In the next round (`fifth-*`) three machines had 60 of 60 clean and one 15 of 20, again also with both switches off.
- FreeBSD's own fault checks (`CHECK`) didn't build twice: options were missing. Then **20 of 20 clean, no wrong lock order and no broken assumption**.

Not shown: USB interrupts on a real chip, network, a real DAC's feedback, and a pulled plug.

## A player that sleeps on the USB core, without touching FreeBSD

Emulator on GitHub, silence, 10 s runs, three each, all USB work on core 0. Interrupts a second **without USB** (the emulator always makes 1,000
of those). [Raw](sleeping-player/).

| Player | Small kernel | Standard kernel | Clean |
|---|---|---|---|
| Never sleeps, own core, 5 pieces of 4 ms | 484-491 | 485-488 | 6 of 6 |
| Never sleeps, own core, 2 pieces of 10 ms | 336-337 | 338-339 | 6 of 6 |
| Sleeps, on core 0, 5 pieces of 4 ms | 147-158 | 151-178 | 6 of 6 |
| **Sleeps, on core 0, 2 pieces of 10 ms** | **8-13** | 14-15 | small 3 of 3, standard 1 of 3 |

So the clock and the signals between cores do go away without changing FreeBSD, if the player rests. The cost is in the last column: with two
pieces, one late turn is a gap (2.5 and 9.3 ms were lost). The FreeBSD changes aim for the same count with a player that never sleeps.
Nothing else was running, and no network. Not run on a Pi.

## The first small kernel

`kernel/BETA` starts from nothing and holds only the Pi 4's parts, the network, USB and one read-only system inside the file. FreeBSD's standard
kernel was built the same way to compare. Both on GitHub, started directly (no U-Boot) in an emulated 4-core Arm computer, safe preset,
silence. Raw: [small-kernel](small-kernel).

| | Small | Standard |
|---|---|---|
| File, with a 1.9 MB system inside | **7.0 MB** | 16.8 MB |
| Memory the kernel holds | **22 MB** | 27 MB |
| The kernel's own threads | **46** | 80 |
| Safe preset, both runs | 10 of 10 and 4 of 4 clean | 10 of 10 and 4 of 4 clean |

Interrupts a second without USB, averages of run 2 (the emulator can't measure USB):

| Busy player on core 1 | Clock | Between cores | Together |
|---|---|---|---|
| Small, as it comes | 236 | 528 | **about 765** |
| Small, all USB work on core 0 | 233 | 252 | **about 485** |
| Standard, all USB work on core 0 | 241 | 248 | about 490 |

- **Shrinking saves size and some memory, not interrupts.**
- **USB work on one core removes about half of the signals between cores.** What stays is about 250 a second, as many as there are pieces (4 ms
  each). Likely: the player's core wakes core 0 to hand over each piece. Pieces of 10 ms should make it 100. Not tried.
- **Failed on the way:** build 1, a warning counts as an error; build 2, FreeBSD includes `sys/uio.h` in `subr_syscall.c` only with KTRACE
  but needs it always; build 3 started but couldn't read its own files, Ubuntu's `makefs` writes the UFS2 format wrong (UFS1 works).
- **Not proven:** that it starts on a Pi. No strict hardening yet. The network port was built in, but the emulator doesn't have that one.

## Lyte OS, ODE and FreeBSD, interrupts

On GitHub (`compare/`), an emulated Cortex-A72 with 4 cores, the same player, safe preset, silence, never sleeping. Without USB, and no music from the network.
Raw: [three-systems](three-systems).

| System | Clock | Between cores | Together | Clean |
|---|---|---|---|---|
| Lyte OS's kernel, 2 cores, one for sound | 7 | 2 | **about 9** | 3 of 3 |
| ODE 0.3.1-beta.2, Pure, quiet kernel, Hi-Fi | 119 | 8 | **about 127** | 1 of 1 |
| The same before Hi-Fi | 156 | 19 | **about 175** | 1 of 1 |
| FreeBSD 15.1 as it comes, `kern.hz=100` | 265 | about 605 | **about 870** | 4 of 6 (late by 22.9 and 14.5 ms) |

- ODE's kernel is a rebuild with its published settings plus the emulator's drivers, from Linux 6.18.70 instead of 6.18.50. Lyte OS's row is its kernel without its own two programs.
- **Not explained:** ODE with ETA only waiting for music had 2,300 to 3,500 interrupts a second on cores 0 and 1. It may be the emulator. The Pi's own count settles it.
- **Failed first:** ODE's settings weren't where the script looked; our counter didn't compile on GitHub's older compiler; the player picked up FreeBSD's USB header on Linux.

## Lyte OS, cores and busy mode

Its kernel, safe preset, 10 seconds, three times each. On a Mac (hardware speed) and on GitHub (emulated processor). Clean runs of 3:

| Set-up | Player | Mac, quiet | Mac, loaded | GitHub, quiet | GitHub, loaded | Interrupts a second, quiet, without USB (Mac) |
|---|---|---|---|---|---|---|
| 1 core | sleeps | 3 | 3 | 2 | 1 | 100 |
| 1 core | busy | 3 | **1** | 3 | 3 | 100 |
| 2 cores | sleeps | 3 | 3 | 3 | 3 | about 360 |
| 2 cores | busy | 2 | 3 | 3 | 3 | about 105 |
| 2 cores, one for sound | sleeps | 3 | 2 | 3 | 3 | about 9 |
| **2 cores, one for sound (Lyte OS)** | **busy** | 3 | 3 | 3 | 3 | **about 6** |
| 4 cores | sleeps | 3 | **1** | 3 | 3 | about 357 |
| 4 cores | busy | 3 | 2 | 3 | 3 | about 105 |
| 4 cores, one for sound | sleeps | 3 | 3 | 3 | 2 | about 257 |
| 4 cores, one for sound | busy | 3 | **0** | 3 | 3 | about 8 |

- **Nothing here is a reason to change Lyte OS.** A core of its own takes the busy player from about 105 to about 6.
- The 0 of 3 on the Mac didn't repeat on GitHub. The Mac has four fast cores, all needed for that run.
- A sleeping player on another core than the USB chip's costs a signal per piece, 250 a second. On the Mac "2 cores, one for sound, sleeps" shows only 9: not explained, on GitHub it was about 258.

## FreeBSD and Lyte OS's kernel, side by side

On one Mac, by turns, three rounds: the same emulated computer (2 cores, 1 GB), pretend DAC, program (`usbplay`, with `eta-usb`), tone and
settings. FreeBSD as on the card. Linux is Lyte OS's kernel plus one driver for the emulator (`CONFIG_PCI_HOST_GENERIC`), its start line, and
sound on core 1. Raw: [bsd-and-linux](bsd-and-linux). A cell is the time lost in 10 seconds.

| Setting | FreeBSD 1 | 2 | 3 | Linux 1 | 2 | 3 |
|---|---|---|---|---|---|---|
| **Safe preset: 5 x 4 ms, tone** | clean | clean | clean | **21.5 ms** | **143.1 ms** | clean |
| 4 x 4 ms | clean | clean | clean | clean | clean | clean |
| 4 x 4 ms, never sleeping | clean | clean | **stuck** | clean | **17.0 ms** | clean |
| 4 x 8 ms | clean | clean | clean | **4.2 ms** | clean | clean |
| 2 x 16 ms | clean | clean | clean | **3.1 ms** | clean | clean |
| 16 x 1 ms | clean | clean | clean | clean | clean | clean |

- **No winner.** The Mac was busier in the Linux rounds that went badly (load 7.0 and 7.5 at the end) than in the clean one (2.7), but one clean FreeBSD round had 5.8, and Lyte OS's real
  receiver, which plays its own way, wasn't in it. On a real Pi that one had nothing missing in 5 minutes at the safe preset.
- "Stuck": the first piece never came back within a second. Once in 18, not explained.
- **USB interrupts can't be compared in QEMU.** Linux gets one a packet here too (1,000 a second), and 100 on the real Pi. QEMU's USB chip ignores
  both ways to ask for fewer: the "no interrupt" mark on a packet (`TRB_TR_BEI`) and the pause between two (`imod`). Only a real Pi can count them.
- Never sleeping, FreeBSD had 230 clock interrupts a second, Linux 6. That is Lyte OS's work on the tick, which FreeBSD would need too.
- FreeBSD: 12 or 13 programs with this test, 76 MB. Nothing has been taken out yet. Not measured for Linux here.

## Test 1 on GitHub

The same script and settings, on FreeBSD 15.1 for PC processors in an emulator on GitHub's machine: all six clean
([raw](github-run-1.txt)), and the recorded tone has no hole. It runs again with every change to the code.

1,000 USB interrupts a second for 1,000 packets, from 1 to 16 ms pieces. **That is the emulator's doing, not a finding about FreeBSD:** see
"FreeBSD and Lyte OS's kernel" below.

**Failed: run 2, all six** ([raw](github-run-2-failed.txt)). The pretend device refused the first request to switch it on.
Why it refused isn't known: 12 more plays from four fresh starts on a Mac were clean. Why everything after it failed is known:

- **A trap in FreeBSD.** It notes a new setting before asking the device (`usbd_set_alt_interface_index`), and skips a request for a
  setting it has already noted. After one refusal it says "done" from then on, while the device is still off. The test now goes by way
  of another setting and asks again, and says so in its output. Our receiver would need the same.

**Failed: run 3, second try** of the same code: all six clean, and the recording silent. The first try had passed.

- **FreeBSD's own sound driver turns the DAC down.** On finding a DAC it sets the DAC's volume, and it is still busy with that when we
  take the DAC over; what it has set by then stays. 17 times out of 17 (one start, 16 resets) the left channel was at its lowest and
  the right one there too (5 times) or at -51.7 dB (12 times). In the runs before, the tone had come out 4.5 dB too soft and our check
  didn't look at the level, so those passed. Now it does, left and right.
- **The way out:** `hint.uaudio.0.disabled=1` keeps that driver off the DAC. 4 resets out of 4 left the volume alone, and the tone came
  out at its full level. The card has it in `/boot/loader.conf`. The kernel we build later will leave the driver out.
- Perhaps the refusal in run 2 was the same driver getting in the way. Not shown.

**Passed: the version with the driver off**, three runs out of three: 18 settings clean, the tone at full level, left and right.

**Our own mistake:** the emulator records at 44.1 kHz unless told otherwise, and the check read it as 48 kHz, so 10 seconds of tone
looked like 9.2. Nothing was missing. The rate is set now.

## Test 1 in an emulator

FreeBSD 15.1 in QEMU 11.2 on a Mac, with QEMU's pretend sound device: 48 kHz, 16 bit, no feedback, one packet a millisecond.

| Card run | Pieces | Sleeps | Time lost | Longest wait | USB interrupts a second | Holes |
|---|---|---|---|---|---|---|
| 1, Mac busy | 4 x 4 ms, silence | yes | **18.8 ms** | 16.67 ms | 665 | **yes** |
| 1, Mac busy | 4 x 4 ms, tone | yes | **40.6 ms** | 24.68 ms | 662 | **yes** |
| 1 | 4 x 4 ms | never | 0.0 ms | 5.32 ms | 661 | no |
| 1 | 4 x 8 ms | yes | -7.0 ms | 9.24 ms | 661 | no |
| 1 | 2 x 16 ms | yes | -6.6 ms | 17.04 ms | 663 | no |
| 1 | 16 x 1 ms | yes | -4.9 ms | 3.65 ms | 669 | no, but reported as "NOT CLEAN" |
| 2, Mac quiet | all six again ([raw](emulator-card-run-2.txt)) | | 0.9 ms at most | 16.81 ms | 659 to 667 | no |
| 3, card with the "ask again" fix ([raw](emulator-card-run-3.txt)) | 2 x 16 ms | yes | **58.4 ms** | 74.22 ms | | **yes**, the other five no |
| 4, card with the volume fix ([raw](emulator-card-run-4.txt)) | 4 x 4 ms, tone | yes | **4.6 ms** | 10.14 ms | | **yes**, the other five no |
| 5, same card ([raw](emulator-card-run-5.txt)) | 16 x 1 ms | yes | **3.9 ms** | 5.85 ms | | **yes**, the other five no |
| 6, same card ([raw](emulator-card-run-6.txt)) | 4 x 8 ms | yes | **124.8 ms** | 133.71 ms | | **yes**, the other five no |

**Failed, or not as hoped**

- **Larger pieces to lower the USB interrupts: not shown here.** From 1 to 16 ms it stays about 660 a second, but in this emulator it does for
  Linux too. By reading, FreeBSD asks for one with
  every packet. On a real DAC that could be 8,000 a second. It needs a change in the kernel.
- **Holes in run 1.** The Mac was compressing and compiling at the time. That is the likely cause, not a proven one: run 2, with the
  Mac quiet, had none.
- **Runs 3 to 6 each had one late setting out of six**, a different one each time. The Mac had other work, but why isn't known. The same
  script on GitHub's machines (PC version of FreeBSD) had no late one in the three runs with the volume fix. A real Pi has to settle it.
- **A core that never sleeps still gets about 230 clock interrupts a second** at `kern.hz=100`. That alone passes our limit of 200.

**Our own mistakes**

- The pass rule counted "finished early" as a hole. Only time lost counts now.
- "Ran dry" stayed at 0 while there were holes, so it was removed. Time lost shows them.

**Not tried:** a real DAC, a real Pi, a high speed DAC, feedback, any rate but 48 kHz.

## Which BSD, from their source code

**NetBSD and OpenBSD: dropped.** Both refuse to let a program send sound straight to a USB device (`ugen.c`). Details and links are in
[research.md](../research.md).
