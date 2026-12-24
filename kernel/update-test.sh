#!/bin/bash
# A whole update in the emulator: sent over the network, written to the card, tried once, given up or kept, and the power cut while it is written.
# On GitHub's Ubuntu, as root, after build.sh UPDATE:   update-test.sh <card.img, gets written to>   SPDX-License-Identifier: MIT
set -u
card=$1 bad=0 vm= new="beta-os 1.99.0-beta.1" old="beta-os $(cat VERSION)" pi='fe80::5054:ff:fe12:3456%tap0'
truncate -s 128M "$card"; : >all.txt; : >console.txt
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
send() { timeout 400 python3 kernel/update-send.py "$pi" "$@" 2>&1 | tee said.txt | sed 's/^/  /'; }
is() { echo "== $1"; shift; "$@"; }
want() { if grep -qF "$1" said.txt; then echo "  ok"; else echo "FAILED: wanted: $1"; bad=1; fi; }
seen() { local i; for ((i = 0; i < $2; i++)); do grep -aqF "$1" console.txt && { echo "  ok: $1"; return; }; sleep 1; done; echo "FAILED: never seen: $1"; bad=1; }

on
is "the first start" send version; want "it runs $old"
is "an older system is refused" send send older.update; want "refused, reason 6"
python3 -c 'b = bytearray(open("newer.update", "rb").read()); b[150] ^= 1; open("wrong.update", "wb").write(b)'; sleep 1
is "a wrong signature is refused" send send wrong.update; want "refused, reason 3"
python3 -c 'b = bytearray(open("newer.update", "rb").read()); b[5000000] ^= 1; open("damaged.update", "wb").write(b)'; sleep 1
is "a damaged system is refused after writing" send send damaged.update; want "refused, reason 12"
sleep 1
is "the power goes while it is written" send send newer.update cut; seen "writing system b" 10; off; on
send version; want "it runs $old"
is "a new system nobody keeps" send send newer.update; want "written after"
seen "ON TRIAL" 90; send version; want "it runs $new"
seen "nobody kept the new system" 240; sleep 5; send version; want "it runs $old"
is "a new system that is kept" send send newer.update; want "written after"
sleep 5; for _ in $(seq 60); do send version >/dev/null; grep -qF "it runs $new" said.txt && break; sleep 1; done; want "it runs $new"
send keep 1.99.0-beta.1; want "kept after"
off; on
is "the power goes: the new one is the usual one" send version; want "it runs $new"
seen "system b, the usual one" 5; off
echo "== the card"; dd if="$card" of=fat.img bs=1M skip=1 count=95 status=none
fsck.vfat -n fat.img | tee fsck.txt; mkdir -p m; mount -o loop,ro fat.img m
cmp -n "$(stat -c %s newer.elf)" newer.elf m/boot/b/kernel && cmp -n "$(stat -c %s kernel.elf)" kernel.elf m/boot/a/kernel && echo "  ok: both systems are whole" || { echo "FAILED: a system on the card is not whole"; bad=1; }
tr -d '\r' <m/RESULTS.TXT >card.txt; umount m; grep -E 'update|ON TRIAL|usual' card.txt
[ $bad = 0 ] && echo "ALL PASSED" || { echo "--- console"; tail -150 all.txt; }
exit $bad
