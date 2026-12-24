#!/bin/sh
# The test card in the emulator:   try-test.sh <card.img, gets written to>   The start-up program and our kernel use the same card here.   SPDX-License-Identifier: MIT
set -eu
cp "$1" run.img; truncate -s 128M run.img; : >all.txt
start() {   # start <text>: until it says that, then the power goes
    rm -f console.txt
    qemu-system-aarch64 -M virt,acpi=off -cpu cortex-a72 -smp 4 -m 1024 -display none -monitor none -bios /usr/share/qemu-efi-aarch64/QEMU_EFI.fd -serial file:console.txt -nic none \
        -drive if=virtio,file=run.img,format=raw,file.locking=off -drive id=sd,if=none,format=raw,file=run.img,file.locking=off -device sdhci-pci -device sd-card,drive=sd & vm=$!
    n=0; until grep -aqE "$1" console.txt 2>/dev/null; do n=$((n + 1)); [ $n -lt 600 ] && kill -0 $vm 2>/dev/null || break; sleep 1; done
    sleep 2; kill -9 $vm 2>/dev/null || true; wait $vm 2>/dev/null || true
    tr -d '\r' <console.txt >>all.txt; echo "--- the power goes" >>all.txt
}
start 'HANGS NOW|THE END'; start 'THE END'
{ mtype -i run.img@@1M ::RESULTS.TXT || true; } | tr -d '\r' | tee results.txt
grep -q '^ALL PASSED' results.txt || { head -150 all.txt; tail -60 all.txt; exit 1; }
