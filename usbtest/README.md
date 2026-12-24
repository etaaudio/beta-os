# Test 1: can FreeBSD play to your DAC?

**Overtaken:** yes, it can. βETA OS plays ETA music on a real Pi 4 ([README](../README.md)). This first test stays for the record.

Takes about 3 minutes, on a Raspberry Pi 4 with a **spare** SD card. Everything on that card is erased.

1. Write `beta-os-test1.img.xz` to the spare card with Raspberry Pi Imager ("Use custom"). Choose "No" if it offers to change settings.
2. Turn the volume **down**. Connect only the DAC and the power. No network cable.
3. Wait 3 minutes. Soon after it starts there is a soft, steady tone for 10 seconds.
4. Unplug the Pi, put the card in your computer and open `RESULTS.TXT`.

Bad results are as useful as good ones: they all go into [docs/results](../docs/results/README.md).

What the answers mean: `OK` is a clean run. `NOT CLEAN` played with holes. `FAIL` says what stopped it. If there is no `RESULTS.TXT`,
FreeBSD itself didn't start.

Expect a very high number of USB interrupts, up to about 8,000 a second. FreeBSD asks for one with every packet; that is a later step.

## By hand

On FreeBSD, as root: `make -C usbtest && usbtest/usbplay -t`. The options are at the top of `usbplay.c`.

On Linux, to compare: `cc -O2 usbtest/usbplay.c eta-usb/usb_dac.c -lm -o usbplay`.

## Making the card

From FreeBSD's own `FreeBSD-15.1-RELEASE-arm64-aarch64-RPI.img`, on a FreeBSD 15.1 machine: put `usbplay` in `/usr/local/bin` and
`rc.local` in `/etc` of its second partition, and the line `hint.uaudio.0.disabled="1"` at the end of `/boot/loader.conf` there: without it
FreeBSD's own sound driver turns the DAC down before we get it. Nothing else is changed.
