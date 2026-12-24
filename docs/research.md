# What the BSDs can do on a Raspberry Pi 4

2026-12-23. Read in the source: FreeBSD `main` for the drivers and `releng/15.1` for kernel options, NetBSD `trunk`, OpenBSD `master`.
"Yes" means the code is there, not that it works on our Pi. What was run, in an emulator, is under "Tried". Since then FreeBSD
plays on a real Pi 4: see [results](results/README.md).

## Which BSD

| | FreeBSD | NetBSD | OpenBSD |
|---|---|---|---|
| Ready-made Pi image | Yes, 15.1 | Not checked | Not checked |
| A program can send sound straight to USB | **Yes** (`usb_generic.c`) | **No**: refused in `ugen.c` | **No**: refused in `ugen.c` |
| Follows a DAC's own clock in its sound driver | Yes, with faults reported in 2026 [1] | No "async playback", by its manual | Has code for it |
| Sound over the Pi 4's USB chip | No report found either way | Trouble reported in 2022 [2] | Trouble reported in 2021 [3] |

**FreeBSD**, because direct USB is how ETA keeps a DAC bit-perfect at the DAC's own pace. The other two would need a new driver first.

1. [FreeBSD bug 295933](https://bugs.freebsd.org/bugzilla/show_bug.cgi?id=295933): fixed in part. Direct USB doesn't use that driver.
2. [NetBSD mailing list](https://mail-index.netbsd.org/current-users/2022/10/03/msg043046.html). Whether it was fixed isn't known.
3. [OpenBSD mailing list](https://go.mail-archive.com/arm@openbsd.org/msg02206.html), with an older kind of USB sound device.

## What we want, against FreeBSD

| Wanted | FreeBSD 15.1 | Work for us |
|---|---|---|
| Pi 4 network port | Yes, `if_genet.c` | An interrupt can come with every packet: no way to group or silence them. A driver change |
| Pi 4 USB chip | Yes, `bcm2838_pci.c`, `bcm2838_xhci.c`, `xhci.c` | - |
| USB reports every 10 ms | The limit is one number, `XHCI_IMOD_DEFAULT`: 0.125 ms now. The chip's field allows up to 16.4 ms. Until it is changed, up to 8,000 interrupts a second: see "Tried" | One line, perhaps two |
| Small pieces for small buffers | Each transfer is counted as at least 1 ms (`usbd_xfer_get_isochronous_start_frame`) | Pieces of 0.125 ms, as in Lyte OS's fast mode, would upset that count: a change, or 1 ms pieces |
| DAC HATs (on the pins, not USB) | **No.** There is no driver for the Pi's I2S sound pins (`sys/arm/broadcom/bcm2835`), nor for the HATs' chips. I2C and SPI are there | A new sound driver, and one for each kind of HAT. Not planned: Lyte OS has none either, ODE plays to HATs |
| No extra copies | Sound is copied once into the kernel; Linux's direct USB shares the memory | Small cost, to be measured |
| No clock tick on the sound core | **No.** Only resting cores skip it. A busy core gets `kern.hz` ticks (1000 by default) and 127 more for statistics | **The hard part.** At `kern.hz=100` still about 227 a second on one core |
| One file, running from memory | Yes: `MD_ROOT` puts the whole system inside the kernel | - |
| Started by the Pi itself, without extra loaders | `LINUX_BOOT_ABI` lets the kernel start like a Linux one | FreeBSD does it through U-Boot. Straight from the Pi's own start-up files is untested |
| Restart if it hangs | Yes, `bcm2835_wdog.c` | - |
| Optimised as one piece (LTO) | **Not offered** for the kernel. Clang is already its compiler | Research of its own, last |

## Tried

2026-12-23, FreeBSD 15.1 in an emulator (QEMU) with its pretend USB sound device. That one is an older, slower kind without
feedback, so this shows only that the way in works. The program is `usbtest/usbplay.c`.

- **FreeBSD's own sound driver must stay off the DAC.** It leaves it turned down or silent ([results](results/README.md)).
- **A program can take the DAC from FreeBSD's sound driver and play to it.** The recorded tone had no holes, in pieces of 1, 4, 8
  and 16 ms. With the computer busy with other work, two of the runs had holes.
- **Larger pieces may not lower the USB interrupts.** From the source, not measured: the emulator can't show it
  ([why](results/README.md)). FreeBSD asks for an interrupt with
  every packet (`xhci.c`, `XHCI_TRB_3_IOC_BIT`). A real DAC gets 8,000 packets a second, so up to 8,000 interrupts, held back only by
  `XHCI_IMOD_DEFAULT`. Linux asks once a piece.
- That one number may be enough, but every packet also leaves two notes in a list of 232 (`XHCI_MAX_EVENTS`). At 10 ms that is about
  160 for the sound alone. Little room to spare; the better change is to ask once a piece.
- **The clock tick is as expected:** about 230 a second on a core that never sleeps, with `kern.hz=100`.

## Hardening

| Protection | FreeBSD 15.1 on a Pi 4 |
|---|---|
| Stack guards | Yes, on by default. The stronger kind Lyte OS uses isn't: our own flag |
| Programs' memory never run as kernel code | Yes |
| A program locked to what it already has open (Capsicum) | Yes, and simpler than Linux's way. **A real gain over Lyte OS** |
| Settings and kernel locked after start (`securelevel`) | Yes |
| No loadable modules | Yes, by leaving them out |
| No program memory both writable and runnable | Yes, a setting |
| Variables cleared before use (`INIT_ALL=zero`) | Yes, a setting (marked broken only on PC processors) |
| Kernel at a random address (KASLR) | Not found in the ARM code |
| Pointer signing, branch guards | Built in, but the Pi 4's processor is too old for them. A Pi 5 has pointer signing |

## Reused from Lyte OS

- **As they are, probably:** ETA's rules (`eta.c`) and `eta-protocol`. No use of Linux found in them.
- **Changed:** `net.c`, small. `usb.c`: finding the DAC and queueing are Linux's own, reading the DAC and its clock isn't.
  The planned shared USB module would carry that second half.
- **New:** the starter. Lyte OS's reads Linux's own files for nearly everything.

## Not known yet

- Whether any USB DAC plays from a Pi 4 under FreeBSD.
- Whether FreeBSD's own Pi page lists problems: it couldn't be read.
- The real interrupts, memory, start-up time, heat and smallest clean buffer.

## What others did to have fewer interrupts on a BSD (2026-12-23)

Read, not tried. We found nobody who stopped the tick on a **busy** FreeBSD core, and no report of a BSD music player that counts interrupts.

| Who | What they did | For us |
|---|---|---|
| FreeBSD 9, [event timers](https://man.freebsd.org/cgi/man.cgi?query=eventtimers&sektion=4) | A resting core skips the ticks it doesn't need | Already on. Doesn't help a core that never rests |
| [A FreeBSD developer list post, 2011](https://lists.freebsd.org/pipermail/freebsd-hackers/2011-March/034618.html) | An early patch for that, `kern.hz=100`, polling removed: about 35-40 a second at rest, one core | Our kernel at 100 Hz already |
| [Tickless try for FreeBSD 8, 2010](https://lists.freebsd.org/pipermail/freebsd-hackers/2010-March/031346.html) | Skipped ticks; the `ticks` counter, scheduler and profiler went wrong | The same places our clock change has to get right |
| [polling(4)](https://man.freebsd.org/polling/4), network cards | No interrupts: the card is looked at on the clock tick and when idle | Was the model for our network step; now the sound core does the looking. `genet` isn't on its list. Advises 1000 Hz or more, which we don't want |
| [RTEMS with rtems-libbsd](https://docs.rtems.org/docs/main/user/package/libbsd/index.html) | Keeps FreeBSD's drivers and network code, replaces its kernel with a small real-time one | A way around the tick. The Pi 4's network driver was [merged in January 2026](https://gitlab.rtems.org/rtems/pkg/rtems-libbsd/-/merge_requests/116). Its branch has no `xhci.c`, so the Pi 4's USB chip would be ours to port |

## ZeeFlow (Linux, read 2026-12-23, commit 5a630b3)

[Comzee/ZeeFlow](https://github.com/Comzee/ZeeFlow): a player, sender and Pi target. All figures are its authors' own; we ran nothing.

- **USB:** its own driver queues 3 transfers of 100 ms and gets 20 USB interrupts a second at 705.6 kHz (1,005 with 1 ms transfers, 110 with 10 ms). The
  feedback is read in long transfers too. It costs 200 to 300 ms of buffer. Measured on a Compute Module 4 with the chip's own USB controller; a
  Pi 4's USB sockets hang on another chip, so it proves nothing about ours.
- **Network:** the Pi 4's port collects packets for up to 3 ms or 128 of them: 84 interrupts a second for about 5,100 packets. For our step 3 this is
  simpler than letting the sound core empty the port: try it first.
- **Whole board:** 226 a second at 705.6 kHz. Its page says that no effect at a DAC's output has been measured.
- **Licence:** texts MIT, its kernel driver GPL-2.0: learn from it, copy none of the driver into FreeBSD's kernel.
