#!/bin/bash
# An update with another system in it, in the emulator: sent over the network, the power cut halfway, tried, kept, and then the other system's one start.
# That machine can't start part 3, so ours has to come back, whole, and not try again. On GitHub's Ubuntu, as root, after build.sh UPDATE with an ode.img:
#   other-test.sh <card.img, gets written to>   SPDX-License-Identifier: MIT
set -u
card=$1 bad=0 vm= new="beta-os 99.0.0-beta.1" old="beta-os $(cat VERSION)" pi='fe80::5054:ff:fe12:3456%tap0'
python3 - "$card" <<'P'
import sys   # an old card, with something behind our parts. An emulated one has to be a power of two
f = open(sys.argv[1], "r+b"); f.seek(98 << 20); f.truncate()
for _ in range(512 - 98): f.write(b"\xff" * (1 << 20))
P
head -c 512 "$card" >table.bin; dd if="$card" of=first.bin bs=1M skip=96 count=2 status=none; sfdisk -d "$card" >before.txt
: >all.txt; : >console.txt
ip tuntap add tap0 mode tap; sysctl -qw net.ipv6.conf.tap0.disable_ipv6=0 net.ipv6.conf.tap0.accept_dad=0; ip link set tap0 up
trap 'kill -9 $vm 2>/dev/null; ip link del tap0; chmod a+r ./*.txt' EXIT
on() {
    : >console.txt
    qemu-system-aarch64 -M virt,acpi=off -cpu cortex-a72 -smp 4 -m 1024 -display none -monitor none -bios /usr/share/qemu-efi-aarch64/QEMU_EFI.fd -serial file:console.txt \
        -netdev tap,id=n,ifname=tap0,script=no,downscript=no -device virtio-net-pci,netdev=n,mac=52:54:00:12:34:56,romfile= \
        -audiodev none,id=a -device qemu-xhci -device usb-audio,audiodev=a \
        -drive if=virtio,file="$card",format=raw,file.locking=off -drive id=sd,if=none,format=raw,file="$card",file.locking=off -device sdhci-pci -device sd-card,drive=sd & vm=$!
}
off() { kill -9 $vm; wait $vm 2>/dev/null; tr -d '\r' <console.txt >>all.txt; echo "--- the power goes" >>all.txt; }
send() { timeout 500 python3 kernel/update-send.py "$pi" "$@" 2>&1 | tee said.txt | sed 's/^/  /'; }
is() { echo "== $1"; shift; "$@"; }
fail() { echo "FAILED: $1"; bad=1; }
want() { if grep -qF "$1" said.txt; then echo "  ok"; else fail "wanted: $1"; fi; }
seen() { local i; for ((i = 0; i < $2; i++)); do grep -aqF "$1" console.txt && { echo "  ok: $1"; return; }; sleep 1; done; fail "never seen: $1"; }

on
is "the first start" send version; want "it runs $old"; want "no way back: not said"; want "it can start: nothing else"
is "a switch without another system" send switch; want "refused, reason 4"
is "the power goes halfway" send send large.update half; want "half of it sent"; seen "with another system in it" 5; off
head -c 512 "$card" | cmp - table.bin && echo "  ok: the table is as it was"
on; send version; want "it runs $old"
is "all of it" send send large.update; want "written after"
seen "ON TRIAL" 90; off; on   # nobody keeps it, and the power goes: the old one is back, and the other system doesn't get its start
send version; want "it runs $old"; want "no way back: not said"; sleep 45
grep -aqF "gets this start" console.txt && fail "the other system started without ours being kept"; seen "another system is on this card" 5
is "and once more, kept this time" send send large.update; want "written after"
seen "ON TRIAL" 90; send switch; want "refused, reason 9"; send keep 99.0.0-beta.1; want "kept after"
seen "the other system gets this start" 90
seen "another system is on this card" 90; sleep 45; send version; want "it runs $new"
want "no way back: yes"; seen "its last start failed" 5   # part 3 never ran here, so nobody wrote autoboot.txt
[ "$(grep -ac 'and gets the next start' console.txt)" = 1 ] || fail "it wants more than one start"
is "somebody asks for the other system" send switch; want "it can start: ode-os"; want "written after"
seen "somebody asked for the other system: it gets this start" 15   # it can't start here either, so ours comes back, and doesn't try again by itself
seen "and can be started; its last start failed" 90; sleep 45; send version; want "it runs $new"; want "it can start: ode-os"
[ "$(grep -ac "gets this start" console.txt)" = 2 ] || fail "it was started again without being asked"   # once after the install, once because somebody asked
off; grep -aE 'other system|another system|card.s table|FAIL' all.txt | sort | uniq -c

echo "== the card"
sfdisk -d "$card" | tee after.txt; grep -E 'img[12] ' before.txt | while read -r l; do grep -qxF "$l" after.txt || echo "CHANGED: $l"; done | tee changed.txt; [ ! -s changed.txt ] || bad=1
echo ', +' | sfdisk --no-reread --no-tell-kernel --force -N 6 "$card" >/dev/null || fail "ODE can't make its last part longer"; sfdisk -d "$card" | tail -6   # as ODE does at its first start
[ "$(sfdisk -d "$card" | grep -c 'start=')" = 6 ] || fail "not six parts"
[ "$(sfdisk -d "$card" | grep -E 'img[1-5] ')" = "$(grep -E 'img[1-5] ' after.txt)" ] || fail "that changed other parts"
d=$(losetup -Pf --show "$card"); sleep 1; mkdir -p m o
for p in 3:BOOT 5:ODE_SYSTEM 6:ODE_DATA; do [ "$(blkid -s LABEL -o value "$d"p${p%:*})" = ${p#*:} ] && echo "  ok: ${p#*:}" || fail "part ${p%:*} isn't ${p#*:}"; done
fsck.vfat -n "$d"p1; fsck.vfat -n "$d"p3 || bad=1; e2fsck -fn "$d"p5 >/dev/null 2>&1 || fail "part 5"; e2fsck -fn "$d"p6 >/dev/null 2>&1 || fail "part 6"
mount -o ro "$d"p3 m; mount -o ro,noload "$d"p5 o; cmp m/copy o/root.sqfs && echo "  ok: the files in it are whole" || bad=1; umount m o
mount -o ro "$d"p1 m; cmp -n "$(stat -c %s newer.elf)" newer.elf m/boot/b/kernel && cmp -n "$(stat -c %s kernel.elf)" kernel.elf m/boot/a/kernel && echo "  ok: both our systems are whole" || fail "a system of ours is not whole"
umount m; losetup -d "$d"; cmp -n 1048576 <(dd if="$card" bs=1M skip=97 count=1 status=none) <(dd if=first.bin bs=1M skip=1 count=1 status=none) || fail "the empty space in front of the plan changed"
[ $bad = 0 ] && echo "ALL PASSED" || { echo "--- console"; tail -150 all.txt; }
exit $bad
