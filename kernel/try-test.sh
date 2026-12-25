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
# the card as a computer sees it: whole, and nothing changed but the notes, the step and which system is usual
fat() { python3 -c 'import sys; open(sys.argv[2], "wb").write(open(sys.argv[1], "rb").read()[1048576:96 * 1048576])' "$1" "$2"; }
fat run.img fat.img; fat "$1" first.img
for f in first.img fat.img; do echo "$f"; xxd -l 64 $f; at=$(($(od -An -tu2 -j14 -N2 $f) * 512)); xxd -s $at -l 32 $f; done
mtype -i run.img@@1M ::RESULTS.TXT >/dev/null || echo "mtools can't read it"
fsck.vfat -n fat.img | tee fsck.txt || true
mkdir -p m f; sudo mount -o loop,ro fat.img m; sudo mount -o loop,ro first.img f
diff -rq f m | tee diff.txt || true
tr -d '\r' <m/RESULTS.TXT | tee results.txt
grep -q '^ALL PASSED' results.txt || { head -150 all.txt; tail -60 all.txt; exit 1; }
! grep -vE 'RESULTS.TXT|STEP.TXT|TRIAL.TXT|loader.conf.local' diff.txt
