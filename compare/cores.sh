#!/bin/sh
# cores.sh NAME "kernel options": Lyte OS's kernel with that many cores, three starts, four ways to play in each.   SPDX-License-Identifier: MIT
. "$(dirname "$0")/lib.sh"
programs
printf 'dir /dev 0755 0 0\nnod /dev/console 0600 0 0 c 5 1\ndir /proc 0755 0 0\ndir /sys 0755 0 0\nfile /init ints 0755 0 0\nfile /play play 0755 0 0\n' >list
./gen_init_cpio list >i.cpio
for r in 1 2 3; do
    pi 300 log -smp 4 -m 1024 -nic none -kernel Image -initrd i.cpio -append "$2 usbcore.autosuspend=-1 console=ttyAMA0 loglevel=4"
    { echo "#### $1, start $r: $2"; tr -d '\r' <log; } | tee -a results.txt
done
