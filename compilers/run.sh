#!/bin/bash
# run.sh: the sound rules built in different ways and timed on a real ARM machine (GitHub's, not a Pi).   SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")/.."
p=lyte-os/eta-protocol/common; pi="-mcpu=cortex-a72+nocrypto"; mkdir -p bench; new=clang-$(ls /usr/bin/clang-[0-9]* | sed 's/.*-//' | sort -n | tail -1)
ways=("clang-18 -O2" "clang-18 -O2 $pi" "clang-18 -O3 $pi" "clang-18 -Os $pi" "clang-18 -O2 $pi -flto" "clang-18 -O3 $pi -flto" "$new -O2 $pi" "$new -O3 $pi -flto"
      "gcc-14 -O2 $pi" "gcc-14 -O3 $pi" "gcc-14 -O2 $pi -flto" "gcc-14 -O3 $pi -flto")
for i in "${!ways[@]}"; do
    w=${ways[$i]}; ld=; [[ $w != clang* ]] || ld=-fuse-ld=${w%% *}; ld=${ld/clang/lld}
    $w $ld -std=gnu11 -D_GNU_SOURCE -static -s compilers/bench.c lyte-os/rx/eta.c $p/eta_proto.c $p/eta_timeline.c -lm -o "bench/$i"
    # the rules alone, as they are linked in: without the C library
    $w -std=gnu11 -D_GNU_SOURCE -fno-lto -c lyte-os/rx/eta.c -o "bench/$i.o"
done
for round in $(seq 11); do for i in "${!ways[@]}"; do taskset -c 1 "bench/$i" >>"bench/$i.txt" || { echo "FAIL ${ways[$i]}: $(tail -1 "bench/$i.txt")"; exit 1; }; done; done
echo "$(uname -m), $(lscpu | sed -n 's/^Model name: *//p'); newest Clang here: $new"
echo "| Built with | ns a send cycle, middle of 11 | lowest | highest | code, bytes |"; echo "|---|---|---|---|---|"
for i in "${!ways[@]}"; do sort -n "bench/$i.txt" | awk -v w="${ways[$i]}" -v c="$(size "bench/$i.o" | awk 'NR==2{print $1}')" '{v[NR]=$1} END {printf "| %s | %s | %s | %s | %s |\n", w, v[6], v[1], v[NR], c}'; done
echo "every sample right in all of them"
