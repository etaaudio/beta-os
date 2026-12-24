#!/bin/sh
# Turns FreeBSD's own FreeBSD-15.1-RELEASE-arm64-aarch64-RPI.img into the music card:
#   make-card.sh <its UFS device, such as /dev/vtbd2s2a> <kernel.elf> <init> <receiver>
# <kernel.elf> "-": a card with standard FreeBSD only. On a FreeBSD 15.1 machine, as root.   SPDX-License-Identifier: MIT
set -e
ufs=$1 fat=${1%s2a}s1 from=$(dirname "$0")
mount "$ufs" /mnt
mkdir -p /mnt/boot/beta /mnt/usr/local/sbin
[ "$2" = - ] || install -m 555 "$2" /mnt/boot/beta/kernel
install -m 755 "$3" /mnt/usr/local/sbin/beta-first
install -m 755 "$4" /mnt/usr/local/sbin/receiver
install -m 755 "$from/fallback.sh" /mnt/etc/rc.local
[ "$2" = - ] || install -m 644 "$from/nextboot.conf" /mnt/boot/nextboot.conf
printf '%s\n' 'autoboot_delay="2"' 'hint.uaudio.0.disabled="1"' >> /mnt/boot/loader.conf   # FreeBSD's sound driver would turn the DAC down
# standard FreeBSD: the cable's own addresses, nothing that listens, nothing that grows or asks.
rm -f /mnt/firstboot /mnt/sbin/nextboot   # the second would delete nextboot.conf at every start
cat > /mnt/etc/rc.conf <<'R'
hostname="Beta-OS"
ifconfig_DEFAULT="up"
ifconfig_DEFAULT_ipv6="inet6 auto_linklocal"
ipv6_activate_all_interfaces="YES"
rtsold_enable="NO"
sshd_enable="NO"
sendmail_enable="NONE"
ntpd_enable="NO"
syslogd_flags="-ss"
cron_enable="NO"
devd_enable="NO"
devmatch_enable="NO"
dumpdev="NO"
powerd_enable="YES"
fsck_y_enable="YES"
R
[ "$2" = - ] || inode=$(stat -f %i /mnt/boot/nextboot.conf)
umount /mnt
if [ "$2" != - ]; then
# where nextboot.conf lies, for again.h: from the start of slice 2, where the UFS part starts 64 KB in
frag=$(printf 'inode %s\nblocks\nquit\n' "$inode" | fsdb -r "$ufs" 2>/dev/null | sed -nE 's/^[[:space:]]*lbn 0 blkno ([0-9]+)$/\1/p')
at=$((frag * 4096 + 65536))
[ "$(dd if="${ufs%a}" bs=512 skip=$((at / 512)) count=1 2>/dev/null | head -1)" = 'nextboot_enable="YES"' ]
fi
mount -t msdosfs "$fat" /mnt
[ "$2" = - ] || echo $at > /mnt/AGAIN.TXT
cat > /mnt/BETA.TXT <<'B'
# Settings of Beta-OS. One a line. A line that starts with # is left alone.

# The name you see in ETA: letters, digits and -
name=Beta-OS

# How much music waits in the Pi, in ms: 10 to 500. ETA can change it too.
buffer_ms=20

# Only to find a fault: 0 switches one of our changes to FreeBSD off.
# collect: USB without interrupts. quiet: no clock on the sound core.
collect=1
quiet=1
# The network port reports packets in groups, at most this many microseconds late. 0: each packet by itself.
group_us=8000
# The sound core takes packets out of the network port itself, which then sends no interrupts. 0: the groups above.
net_collect=1
B
sed -i '' -e 's/$/\r/' /mnt/BETA.TXT   # for Windows' Notepad
# full speed from the start: our kernel can't change the Pi's speed, and it would stay at 600 MHz. No overvolting, so no mark in the chip
printf '\n[all]\nforce_turbo=1\n' >> /mnt/config.txt
cat /mnt/config.txt; ls -l /mnt/*.TXT
umount /mnt
echo CARD MADE
