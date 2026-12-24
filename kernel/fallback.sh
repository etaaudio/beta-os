#!/bin/sh
# /etc/rc.local of test card 2. The card starts our small kernel once (nextboot.conf) and standard FreeBSD after that. If the small one
# didn't finish, this adds what the standard one can do, so that one try gives an answer.   SPDX-License-Identifier: MIT
out=/boot/efi/RESULTS.TXT
grep -q '^THE END' $out 2>/dev/null && exit 0
E=; usbconfig | grep -q QEMU && E=-e
{
    echo; echo "#### standard FreeBSD: our small kernel did not finish"
    freebsd-version; sysctl -n hw.fdt.model 2>/dev/null; usbconfig
    for a in "-t -n 5 -s 10" "-w -n 5 -s 10"; do echo "== $a"; timeout 40 /usr/local/bin/usbplay $E $a 2>&1; sync; done
    dmesg | grep -i -e usb -e xhci
    echo "THE END of the standard test"
} >> $out
sync
