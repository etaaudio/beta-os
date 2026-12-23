# What we tried, and what came out

Everything goes here as it happens, newest first: what worked, what failed, and what we got wrong. Raw output lies next to this file.
A failure stays in the list after it is fixed. Each entry says where it ran; an emulator proves nothing about a real DAC.

## What counts as success

The safe preset: 20 ms waiting for the DAC, as in Lyte OS's best tested setting (20 ms buffer, 0.5 ms sends). Test 1 plays it first, with
the tone. The other settings are there to learn from and some will fail. It was added after the runs below,
which had 16 or 32 ms.

## 2026-12-23: FreeBSD and Lyte OS's kernel, side by side

On one Mac, by turns, three rounds: the same emulated computer (2 cores, 1 GB), pretend DAC, program (`usbplay`, with `eta-usb`), tone and
settings. FreeBSD as on the card. Linux is Lyte OS's kernel plus one driver for the emulator (`CONFIG_PCI_HOST_GENERIC`), its start line, and
sound on core 1. Raw: [2026-12-23-bsd-and-linux](2026-12-23-bsd-and-linux). A cell is the time lost in 10 seconds.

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

## 2026-12-23: test 1 on GitHub

The same script and settings, on FreeBSD 15.1 for PC processors in an emulator on GitHub's machine: all six clean
([raw](2026-12-23-github-run-1.txt)), and the recorded tone has no hole. It runs again with every change to the code.

1,000 USB interrupts a second for 1,000 packets, from 1 to 16 ms pieces. **That is the emulator's doing, not a finding about FreeBSD:** see
"FreeBSD and Lyte OS's kernel" below.

**Failed: run 2, all six** ([raw](2026-12-23-github-run-2-failed.txt)). The pretend device refused the first request to switch it on.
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

## 2026-12-23: test 1 in an emulator

FreeBSD 15.1 in QEMU 11.2 on a Mac, with QEMU's pretend sound device: 48 kHz, 16 bit, no feedback, one packet a millisecond.

| Card run | Pieces | Sleeps | Time lost | Longest wait | USB interrupts a second | Holes |
|---|---|---|---|---|---|---|
| 1, Mac busy | 4 x 4 ms, silence | yes | **18.8 ms** | 16.67 ms | 665 | **yes** |
| 1, Mac busy | 4 x 4 ms, tone | yes | **40.6 ms** | 24.68 ms | 662 | **yes** |
| 1 | 4 x 4 ms | never | 0.0 ms | 5.32 ms | 661 | no |
| 1 | 4 x 8 ms | yes | -7.0 ms | 9.24 ms | 661 | no |
| 1 | 2 x 16 ms | yes | -6.6 ms | 17.04 ms | 663 | no |
| 1 | 16 x 1 ms | yes | -4.9 ms | 3.65 ms | 669 | no, but reported as "NOT CLEAN" |
| 2, Mac quiet | all six again ([raw](2026-12-23-emulator-card-run-2.txt)) | | 0.9 ms at most | 16.81 ms | 659 to 667 | no |
| 3, card with the "ask again" fix ([raw](2026-12-23-emulator-card-run-3.txt)) | 2 x 16 ms | yes | **58.4 ms** | 74.22 ms | | **yes**, the other five no |
| 4, card with the volume fix ([raw](2026-12-23-emulator-card-run-4.txt)) | 4 x 4 ms, tone | yes | **4.6 ms** | 10.14 ms | | **yes**, the other five no |
| 5, same card ([raw](2026-12-23-emulator-card-run-5.txt)) | 16 x 1 ms | yes | **3.9 ms** | 5.85 ms | | **yes**, the other five no |
| 6, same card ([raw](2026-12-23-emulator-card-run-6.txt)) | 4 x 8 ms | yes | **124.8 ms** | 133.71 ms | | **yes**, the other five no |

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

## 2026-12-23: which BSD, from their source code

**NetBSD and OpenBSD: dropped.** Both refuse to let a program send sound straight to a USB device (`ugen.c`). Details and links are in
[research.md](../research.md).
