#!/bin/bash
# Does βETA OS know how the other system's one start went, and can it be started again? Its own code on a card in a file, and on it ODE's own steps: as root with Linux's FAT, as on the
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
says "our system wasn't kept, so ODE was never tried" "nothing, can start" a; says "the same at the next start" "nothing, can start" a
says "and it doesn't wait for a later system of ours" "nothing, can start" b
new; beta bring; beta bring-half >half && exit 1; beta start >half && exit 1; grep -q "isn't whole" half; echo "ok   half of an ODE over one that waits gets no start"
new; beta bring; printf '\x83' | dd of=c bs=1 seek=$((446 + 32 + 4)) conv=notrunc status=none; beta start >half && exit 1; grep -q "something else's" half
says "part 3 is something else's, so ODE was never tried" "nothing" b
new; tried; stays; says "ODE stayed" "nothing, can start" b
new; tried; stays; back; says "ODE stayed, then went back" "nothing, can start" b; says "the same at the next start" "nothing, can start" b
new; tried; cp c was; says "the trial failed, seen on trial" "no way back, can start" b trial; cmp c was
says "the trial failed" "no way back, can start" b; says "the same at the next start" "no way back, can start" b
beta bring-half >/dev/null && exit 1; says "half of a new ODE came" "no way back" b
beta start >half && exit 1; grep -q "isn't whole" half; echo "ok   half of an ODE gets no start"
beta bring; says "a new ODE waits after a failed one" "no way back, waits" b; says "and our system wasn't kept" "no way back, can start" a
beta bring; beta start; stays; back; says "the new ODE stayed" "nothing, can start" b
tried; says "the next one failed: the old trace doesn't count" "no way back, can start" b
sleep 2; tried; stays; back; says "and one more stayed" "nothing, can start" b
new; tried; old_version; says "an earlier version tried it, and it failed" "no way back, can start" b
new; tried; old_version; stays; back; says "an earlier version tried it, and it stayed" "nothing, can start" b
new; beta bring; old_version; says "an earlier version brought it, but it was never tried" "nothing, can start" a; says "the same at the next start" "nothing, can start" a
new; beta bring; old_version; beta bring-half >half && exit 1; says "an earlier version brought it, and half of another came before its start" "nothing" b
# somebody asks for ODE later: another start, once, as the first one was. Never autoboot.txt or the table are written, and only the plan until ODE has stayed once
refused() { local why=$1; shift; cp c was; beta "$@" >no && exit 1; grep -q "$why" no; cmp c was; }
new; refused "can't read the card" switch; echo "ok   no ODE on the card: no switch, and nothing is written"
beta bring; refused "can't be started" switch; echo "ok   ODE waits for its first start: no switch"
new; tried; stays; back; says "ODE is there, and βETA OS runs" "nothing, can start" b
cp c was; beta switch; beta switch; cmp c was; echo "ok   the switch, asked twice, writes nothing on the card"
says "ODE didn't come up, or the power went: βETA OS runs, and can be asked again" "nothing, can start" b
stays; back; says "ODE came up, and went back" "nothing, can start" b
new; tried; stays; back; old_version; beta switch; says "an earlier version put it there, and it stayed" "nothing, can start" b
new; tried; says "its first start failed" "no way back, can start" b
refused "can't write the plan" switch-cut; says "asked again, and the power goes at that write" "no way back, can start" b
cp c was; beta switch; cmp -n $((98 * 1048576)) c was; cmp -i $((98 * 1048576 + 512)) c was; echo "ok   asked again, one sector changes, the plan"
stays; back; says "and that time it came up" "nothing, can start" b
cp c was; beta bring-start >half && exit 1; cmp c was; says "a new ODE was cancelled before it touched the old one" "nothing, can start" b
beta bring-half >half && exit 1; refused "can't be started" switch; says "half of a new ODE lies over it: no switch" "nothing" b
sleep 2; tried; stays; back; says "a whole one again" "nothing, can start" b
cp c whole; printf '\x83' | dd of=c bs=1 seek=$((446 + 32 + 4)) conv=notrunc status=none; refused "can't be started" switch; says "part 3 became something else's: no switch" "nothing" b
cp whole c; dd if=/dev/zero of=c bs=1 seek=$((446 + 32)) count=32 conv=notrunc status=none; refused "can't be started" switch; says "its parts were deleted: no switch" "nothing" b
echo "how the other system's start went: ok, $n answers"
