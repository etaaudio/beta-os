#!/bin/bash
# Does βETA OS know how the other system's one start went? Its own code on a card in a file, and on it ODE's own steps: as root with Linux's FAT, as on the
# Pi, else with mtools. After other-test.c was built:   trial-test.sh <that program>   SPDX-License-Identifier: MIT
set -eu
t=$(realpath "$1") here=$(realpath "$(dirname "$0")") d=$(mktemp -d) n=0; trap 'umount "$d/m" 2>/dev/null || true; rm -rf "$d"' EXIT; cd "$d"
truncate -s 8M ode; printf '2048,2048,c\n4096,2048,83\n6144,2048,83\n' | sfdisk -q ode; for i in 1 2 3; do head -c 300000 /dev/urandom | dd of=ode bs=1M seek=$i conv=notrunc status=none; done
head -c 500001 /dev/urandom >k; python3 "$here/with-other.py" k ode f >/dev/null
truncate -s 128M empty; printf '2048,194560,c\n196608,2048,a5\n' | sfdisk -q empty; mkfs.vfat -F 16 -s 16 -r 512 -n BETA-OS --offset 2048 empty 97280 >/dev/null 2>&1
echo log >RESULTS.TXT; mcopy -i empty@@1M RESULTS.TXT ::
mkdir m; if mount -o loop,offset=1M,noatime empty m 2>/dev/null; then umount m; linux=1; echo "with Linux's FAT"; else linux=; echo "with mtools"; [ -z "${CI:-}" ] || exit 1; fi

new() { cp empty c; }
beta() { "$t" f k c "$@"; }
says() { local is; is=$(beta look "${@:3}"); n=$((n + 1)); [ "$is" = "$2" ] || { echo "FAILED: $1: wanted '$2', is '$is'"; exit 1; }; echo "ok   $1: $2"; }
tried() { beta bring; beta start; }
stays() {   # web/updates.py's _write_atomic
    if [ $linux ]; then mount -o loop,offset=1M,noatime c m; python3 -c 'import os
with open("m/autoboot.txt.tmp", "w") as f: f.write("[all]\nboot_partition=3\n"); f.flush(); os.fsync(f.fileno())
os.replace("m/autoboot.txt.tmp", "m/autoboot.txt"); os.sync()'; umount m
    else printf '[all]\nboot_partition=3\n' >a; mcopy -i c@@1M a ::autoboot.txt.tmp; mren -i c@@1M ::autoboot.txt.tmp autoboot.txt; fi; }
back() { if [ $linux ]; then mount -o loop,offset=1M,noatime c m; rm m/autoboot.txt; umount m; else mdel -i c@@1M ::autoboot.txt; fi; }
old_version() { printf '\0\0\0\0\0\0\0' | dd of=c bs=1 seek=$((98 * 1048576 + 49)) conv=notrunc status=none; }   # its plan didn't say more

new; says "no ODE yet" "nothing" a
beta bring; cp c was; says "ODE waits, our system on trial" "nothing, waits" b trial; cmp c was
says "ODE waits, our system kept" "nothing, waits" b
says "our system wasn't kept, so ODE was never tried" "nothing" a; says "the same at the next start" "nothing" a
says "and it doesn't wait for a later system of ours" "nothing" b
new; beta bring; beta bring-half >half && exit 1; beta start >half && exit 1; grep -q "isn't whole" half; echo "ok   half of an ODE over one that waits gets no start"
new; beta bring; printf '\x83' | dd of=c bs=1 seek=$((446 + 32 + 4)) conv=notrunc status=none; beta start >half && exit 1; grep -q "something else's" half
says "part 3 is something else's, so ODE was never tried" "nothing" b
new; tried; stays; says "ODE stayed" "nothing" b
new; tried; stays; back; says "ODE stayed, then went back" "nothing" b; says "the same at the next start" "nothing" b
new; tried; cp c was; says "the trial failed, seen on trial" "no way back" b trial; cmp c was
says "the trial failed" "no way back" b; says "the same at the next start" "no way back" b
beta bring-half >/dev/null && exit 1; says "half of a new ODE came" "no way back" b
beta start >half && exit 1; grep -q "isn't whole" half; echo "ok   half of an ODE gets no start"
beta bring; says "a new ODE waits after a failed one" "no way back, waits" b; says "and our system wasn't kept" "no way back" a
beta bring; beta start; stays; back; says "the new ODE stayed" "nothing" b
tried; says "the next one failed: the old trace doesn't count" "no way back" b
sleep 2; tried; stays; back; says "and one more stayed" "nothing" b
new; tried; old_version; says "an earlier version tried it, and it failed" "no way back" b
new; tried; old_version; stays; back; says "an earlier version tried it, and it stayed" "nothing" b
new; beta bring; old_version; says "an earlier version brought it, but it was never tried" "nothing" a; says "the same at the next start" "nothing" a
new; beta bring; old_version; beta bring-half >half && exit 1; says "an earlier version brought it, and half of another came before its start" "nothing" b
echo "how the other system's start went: ok, $n answers"
