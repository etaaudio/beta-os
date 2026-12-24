#!/bin/sh
# Turns FreeBSD's own FreeBSD-15.1-RELEASE-arm64-aarch64-RPI.img into test card 2: make-card.sh <its second partition's UFS device> <kernel.elf>
# On a FreeBSD 15.1 machine, as root, from the top of this repository.   SPDX-License-Identifier: MIT
set -e
make -C usbtest
mount "$1" /mnt
mkdir -p /mnt/usr/local/bin /mnt/boot/beta
install -m 755 usbtest/usbplay /mnt/usr/local/bin/
install -m 755 kernel/fallback.sh /mnt/etc/rc.local
install -m 555 "$2" /mnt/boot/beta/kernel
install -m 644 kernel/nextboot.conf /mnt/boot/nextboot.conf
echo 'hint.uaudio.0.disabled="1"' >> /mnt/boot/loader.conf   # FreeBSD's sound driver would turn the DAC down before we get it
cat /mnt/boot/loader.conf; ls -l /mnt/boot/beta /mnt/etc/rc.local
umount /mnt
echo CARD MADE
