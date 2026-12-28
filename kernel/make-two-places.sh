#!/bin/sh
# Turns a published card into one with two places for the system and "try once":   make-two-places.sh <card.img> <kernel.elf>
# On Linux, with mtools, makefs and sfdisk.   SPDX-License-Identifier: MIT
set -eu
img=$1 fat="$1@@1M" room=16777216   # both places have this size for good; an update only overwrites what is inside
[ "$(stat -c %s "$2")" -le $room ]
cp "$2" place; truncate -s $room place
mdeltree -i "$fat" ::/boot/kernel; mmd -i "$fat" ::/boot/a ::/boot/b
for p in a b; do mcopy -i "$fat" place ::/boot/$p/kernel; done
sector() { python3 -c 'import sys; t = sys.argv[1].encode().decode("unicode_escape").encode(); sys.stdout.buffer.write(t + b"#" * (511 - len(t)) + b"\n")' "$1"; }
mtype -i "$fat" ::/boot/loader.conf >loader.conf; echo 'nextboot_conf="disk0s2:/nextboot.conf"' >>loader.conf
# ms; FreeBSD's own are 300, 20 and 10. For DACs behind USB isolators, which can be slow to wake up. Not tried on a real one yet
printf 'hw.usb.timings.%s\n' 'port_powerup_delay="2000"' 'port_reset_recovery="200"' 'set_address_settle="100"' >>loader.conf
mcopy -o -i "$fat" loader.conf ::/boot/loader.conf
sector 'kernel="a"\n' >loader.conf.local; mcopy -i "$fat" loader.conf.local ::/boot/loader.conf.local
rm -rf once; mkdir once; sector 'nextboot_enable="NO" \nkernel="b"\n' >once/nextboot.conf
makefs -t ffs -B little -s 1m once.ufs once; [ "$(stat -c %s once.ufs)" = 1048576 ]
end=$((96 * 2048)); truncate -s 98M "$img"
echo "$end,2048,a5" | sfdisk -q --append "$img"; dd if=once.ufs of="$img" bs=512 seek=$end conv=notrunc status=none
sfdisk -l "$img"; mdir -i "$fat" ::/boot ::/boot/a ::/boot/b; cat loader.conf
