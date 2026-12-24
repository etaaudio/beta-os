#!/bin/sh
# /etc/rc.local of the music card: standard FreeBSD only runs if our small kernel didn't get going last time. It plays music too, with more
# interrupts.   SPDX-License-Identifier: MIT
out=/boot/efi/RESULTS.TXT
{ echo; echo "#### standard FreeBSD runs$([ ! -f /boot/beta/kernel ] || echo ": our small kernel did not start well")"; freebsd-version; usbconfig; dmesg | grep -E '^(genet|xhci|usbus|ugen)' | grep -vi address; } >> $out 2>&1
# It has worked before: it gets the next start again. In place, as kernel/again.h needs the file where it is.
if [ -f /boot/nextboot.conf ] && grep -q '^#### the small kernel runs' $out; then
    printf 'nextboot_enable="YES"' | dd of=/boot/nextboot.conf conv=notrunc 2>/dev/null
    echo "the next start tries the small kernel again" >> $out
fi
sync
daemon -f /usr/local/sbin/beta-first
