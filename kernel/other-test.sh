#!/bin/bash
# The other system's start in the emulator, up to the restart: that machine can't start part 3, so ours has to come back, whole, and not try again.
# On GitHub's Ubuntu, as root, after build.sh MUSIC:   other-test.sh <card.img with an ODE behind it, gets written to>   SPDX-License-Identifier: MIT
set -u
card=$1 bad=0; : >all.txt
python3 -c 'import sys; f = open(sys.argv[1], "r+b"); f.truncate(1 << 28)' "$card"   # an emulated card has to be a power of two
sfdisk -d "$card" >before.txt; dd if="$card" of=first.bin bs=1M skip=96 count=2 status=none
start() {   # start <text>: until it says that, then the power goes
    : >console.txt
    qemu-system-aarch64 -M virt,acpi=off -cpu cortex-a72 -smp 4 -m 1024 -display none -monitor none -bios /usr/share/qemu-efi-aarch64/QEMU_EFI.fd -serial file:console.txt -nic none \
        -audiodev none,id=a -device qemu-xhci -device usb-audio,audiodev=a \
        -drive if=virtio,file="$card",format=raw,file.locking=off -drive id=sd,if=none,format=raw,file="$card",file.locking=off -device sdhci-pci -device sd-card,drive=sd & vm=$!
    for _ in $(seq 240); do grep -aqF "$1" console.txt && break; sleep 1; done
    grep -aqF "$1" console.txt && echo "  ok: $1" || { echo "FAILED: never seen: $1"; bad=1; }
    sleep 3; kill -9 $vm; wait $vm 2>/dev/null; tr -d '\r' <console.txt >>all.txt
}
start "not again"
grep -aE 'other system|card.s table|FAIL' all.txt | sort | uniq -c
grep -qF "written, with the card in use" all.txt || { echo "FAILED: the table wasn't written"; bad=1; }
sfdisk -d "$card" | tee after.txt; head -20 before.txt | grep -E '^/|img[12]' | while read -r l; do grep -qxF "$l" after.txt || echo "CHANGED: $l"; done | tee changed.txt; [ ! -s changed.txt ] || bad=1
[ "$(grep -c 'start=' after.txt)" = 6 ] || { echo "FAILED: not six parts"; bad=1; }
d=$(losetup -Pf --show "$card"); sleep 1; mkdir -p m
for p in 3:BOOT 5:ODE_SYSTEM 6:ODE_DATA; do blkid "$d"p${p%:*}; [ "$(blkid -s LABEL -o value "$d"p${p%:*})" = ${p#*:} ] || { echo "FAILED: part ${p%:*} isn't ${p#*:}"; bad=1; }; done
fsck.vfat -n "$d"p1; fsck.vfat -n "$d"p3 || bad=1; e2fsck -fn "$d"p5 >/dev/null 2>&1 || { echo "FAILED: part 5"; bad=1; }
losetup -d "$d"; dd if="$card" of=now.bin bs=1M skip=96 count=2 status=none; cmp first.bin now.bin && echo "  ok: our small part is as it was"
[ $bad = 0 ] && echo "ALL PASSED" || { echo "--- console"; tail -120 all.txt; }
exit $bad
