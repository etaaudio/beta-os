#!/bin/bash
# A small stand-in for ODE's card, with its three parts and something in them:   stand-in-ode.sh <new ode.img>   SPDX-License-Identifier: MIT
set -eu
truncate -s 180M "$1"; printf '2048,131072,c\n133120,196608,83\n329728,32768,83\n' | sfdisk -q "$1"
mkfs.vfat -F 32 -s 1 -n BOOT --offset 2048 "$1" 65536 >/dev/null
d=$(mktemp -d); head -c 40000000 /dev/urandom >"$d/root.sqfs"
mcopy -i "$1@@1M" "$d/root.sqfs" ::/copy
truncate -s 96M s; mkfs.ext4 -q -L ODE_SYSTEM -d "$d" s; dd if=s of="$1" bs=1M seek=65 conv=notrunc status=none
truncate -s 16M s; mkfs.ext4 -q -L ODE_DATA s; dd if=s of="$1" bs=1M seek=161 conv=notrunc status=none
rm -r s "$d"
