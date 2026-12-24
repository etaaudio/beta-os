#!/bin/sh
# The small card: the Pi's start-up files, FreeBSD's loader and our kernel, which holds the whole system. No other FreeBSD, so nothing to fall
# back on:   make-small-card.sh <a music card's UFS device, such as /dev/vtbd2s2a> <an empty disk of 96 MB, such as /dev/vtbd3> <kernel.elf>
# On a FreeBSD 15.1 machine, as root.   SPDX-License-Identifier: MIT
set -e
mkdir -p /tmp/ufs /tmp/fat /tmp/new
mount -r "$1" /tmp/ufs; mount -r -t msdosfs "${1%s2a}s1" /tmp/fat
gpart create -s MBR "$2"; gpart add -t fat32lba -b 2048 "$2"; gpart set -a active -i 1 "$2"
newfs_msdos -F 16 -L BETA-OS "$2s1" >/dev/null
mount -t msdosfs -o longnames "$2s1" /tmp/new
cp -R /tmp/fat/ /tmp/new; rm -rf /tmp/new/AGAIN.TXT /tmp/new/RESULTS.TXT /tmp/new/.[!.]*
mkdir -p /tmp/new/boot/kernel
cp -R /tmp/ufs/boot/defaults /tmp/ufs/boot/lua /tmp/new/boot/
cp "$3" /tmp/new/boot/kernel/kernel
printf '%s\n' 'autoboot_delay="0"' 'beastie_disable="YES"' 'vfs.root.mountfrom="ufs:/dev/md0"' 'umodem_load="NO"' > /tmp/new/boot/loader.conf
cat /tmp/ufs/boot/loader.conf; find /tmp/new/boot /tmp/new/EFI /tmp/new/efi -type f 2>/dev/null | head -40; df -h /tmp/new
umount /tmp/new /tmp/fat /tmp/ufs
echo SMALL CARD MADE
