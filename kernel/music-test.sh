#!/bin/bash
# ETA's real Linux sender plays over a network to the card's kernel in an emulator, and what reached the DAC is compared with what was sent.
# CORES="<what>": instead, the interrupts of each core while music plays, 20 s after its start, 40 s long. SMP: how many cores there are.
# Run by build.sh on GitHub's Ubuntu, as root, in the top folder: music-test.sh. Wants kernel.bin and sd.img. Leaves *.wav and *.log.   SPDX-License-Identifier: MIT
set -u
top=$PWD bad=0 c=lyte-os/eta-protocol/common
export XDG_STATE_HOME=$top/state
fail() { echo "FAILED: $*"; bad=1; }

get() { git clone -q --depth 1 --recurse-submodules --shallow-submodules "$@" https://github.com/etaaudio/eta-sender eta-sender; }
get --branch usb-blocks 2>/dev/null || get || exit 1   # the branch: until `rx usb` is in main
echo "eta-sender $(git -C eta-sender rev-parse --short HEAD)"
(cd eta-sender/linux && p=../eta-protocol/common && gcc -O2 -std=c11 -D_GNU_SOURCE -I$p eta-send/{main,net_tx,net_tx_udp,status,player}.c ../tests/stub_drv.c \
    $p/eta_{conf,proto,timeline,clock,testsignal,format,decode,flac}.c -o "$top/eta-send" -lm -lpthread) || exit 1
gcc -O2 -std=gnu11 -Wall -Wextra -Werror -I$c kernel/heard.c $c/eta_{testsignal,proto}.c -o heard || exit 1
# burst.wav: the start of the same test signal as a file of 0.6 s, for the sender's player
gcc -O2 -std=gnu11 -I$c -x c - -x none $c/eta_{testsignal,proto}.c -o burst <<'END' || exit 1
#include "eta_testsignal.h"
#include <stdio.h>
int main(void) { static uint8_t b[28800 * 4]; eta_ts t = { 7, 0, 16 }; return eta_ts_fill(&t, ETA_FMT_S16_LE, 0, 28800, b) || fwrite(b, 4, 28800, stdout) != 28800; }
END
./burst | python3 -I -c 'import sys, wave
w = wave.open("burst.wav", "wb"); w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000); w.writeframes(sys.stdin.buffer.read())' || exit 1

ip tuntap add tap0 mode tap || exit 1
sysctl -qw net.ipv6.conf.tap0.disable_ipv6=0 net.ipv6.conf.tap0.accept_dad=0
ip link set tap0 up
guest=fe80::5054:ff:fe12:3456%tap0
: >console.txt
timeout 900 qemu-system-aarch64 -M virt -cpu cortex-a72 -smp ${SMP:-4} -m 1024 -display none -monitor unix:monitor,server=on,wait=off \
    -netdev tap,id=n,ifname=tap0,script=no,downscript=no -device virtio-net-pci,netdev=n,mac=52:54:00:12:34:56,romfile= \
    -audiodev wav,id=a,path=heard.wav,out.frequency=48000,out.channels=2,out.format=s16 \
    -drive id=sd,if=none,format=raw,file=sd.img -device sdhci-pci -device sd-card,drive=sd \
    -device qemu-xhci -device usb-audio,audiodev=a,id=dac -serial file:console.txt -kernel kernel.bin & vm=$!
trap 'kill $vm 2>/dev/null; pkill -x eta-send; ip link del tap0 2>/dev/null; chmod -R a+rX "$top"/*.log "$top"/*.wav "$top"/console.txt 2>/dev/null' EXIT

monitor() { python3 -I -c 'import socket, sys, time
s = socket.socket(socket.AF_UNIX); s.connect("monitor"); s.sendall(sys.argv[1].encode() + b"\n"); time.sleep(.3)' "$1"; }
count() { grep -ac "$1" console.txt; }
good() { local i; for ((i = 0; i < $2 * 5; i++)); do [ "$(count 'receiver: DAC good')" -gt "$1" ] && return 0; kill -0 $vm 2>/dev/null || return 1; sleep .2; done; return 1; }   # good <times before> <seconds>
size() { stat -c %s heard.wav 2>/dev/null || echo 44; }
steal() { awk '/^cpu /{print $9}' /proc/stat; }

# watch <name>: how long the emulated computer, or this one, stood still meanwhile
watch() { st=$(steal); ping -6 -D -i .1 "$guest" >"$1.ping.log" 2>&1 & pinger=$!; }
stalls() {
    kill -INT $pinger; wait $pinger 2>/dev/null
    echo "  emulated computer's slowest answers, ms: $(sed -n 's/.*time=\([0-9.]*\).*/\1/p' "$1.ping.log" | sort -rn | head -3 | tr '\n' ' '), $(grep -o '[0-9.]*% packet loss' "$1.ping.log"); this computer: load $(cut -d' ' -f1 /proc/loadavg) on $(nproc) cores, $(($(steal) - st)) ticks taken by others"
}
send() { chrt -f 40 ./eta-send --iface tap0 --udp --device-id-file "$top/pc" --status-socket "$top/ask" --format S16_LE --rate 48000 --cycle 500 --testsignal 7 "$@"; }
stop_sender() { pkill -TERM -x eta-send; for _ in $(seq 30); do pgrep -x eta-send >/dev/null || return; sleep .1; done; pkill -KILL -x eta-send; }

# judge <name> <first byte> <frames at least> <only one stream? 1|0>: the last stream has to be whole and exact
judge() {
    sleep 1
    [ "$(size)" -ge "$2" ] || set -- "$1" 44 "$3" "$4"   # a DAC plugged in again starts a new recording
    ./heard heard.wav 7 "$2" >"$1.heard.log"
    sed 's/^/  /' "$1.heard.log" | tail -6
    grep -a 'level' "$1.log" | tail -1 | cut -c1-170 | sed 's/^/  sender: /'
    local l; l=$(grep '^stream' "$1.heard.log" | tail -1)
    [[ $l =~ from\ 0,\ ([0-9]+)\ frames,\ 0\ wrong,\ 0\ silent\ inside,\ 0\ jumps ]] && [ "${BASH_REMATCH[1]}" -ge "$3" ] && { [ "$4" = 0 ] || [ "$(grep -c '^stream' "$1.heard.log")" = 1 ]; }
}

minute() {
    local at; at=$(size)
    send --seconds 60 >"$1.log" 2>&1
    judge "$1" "$at" 2879000 1
}
unplug() {   # unplug <name> <seconds>: in the middle of the music; the sender has to come back by itself
    send >"$1.log" 2>&1 &
    sleep 5
    local g l; g=$(count 'receiver: DAC good'); l=$(count 'receiver: DAC lost')
    monitor "device_del dac"; sleep "$2"; cp heard.wav "$1.before.wav"
    [ "$(count 'receiver: DAC lost')" -gt "$l" ] || echo "  the receiver never said that the DAC was lost"
    monitor "device_add usb-audio,audiodev=a,id=dac"
    good "$g" 30 && sleep 15 || echo "  the DAC did not come back within 30 s"
    stop_sender
    judge "$1" 44 384000 0
}
stall() {
    local at; at=$(size)
    send >"$1.log" 2>&1 &
    sleep 5; pkill -STOP -x eta-send; sleep 1; pkill -CONT -x eta-send; sleep 12
    stop_sender
    judge "$1" "$at" 384000 0
}
ask() { python3 -I -c 'import socket, sys
s = socket.socket(socket.AF_UNIX); s.settimeout(5); s.connect(sys.argv[1]); s.sendall(sys.argv[2].encode() + b"\n"); print("  asked for", sys.argv[2] + ":", s.recv(4096).decode().strip()[:160])' "$top/ask" "$1"; }
blocks() {   # the size of USB's blocks, while music plays. QEMU's DAC takes a packet a millisecond: 0.125 has to be refused, and the music to go on
    local at one two; at=$(size); one=$(count 'blocks of 1000 us'); two=$(count 'blocks of 2000 us')
    send >"$1.log" 2>&1 &
    sleep 5; ask "rx usb 1"; sleep 7; ask "rx usb 0.125"; sleep 5; ask "rx usb auto"; sleep 12
    stop_sender
    judge "$1" "$at" 384000 0 || return 1
    [ "$(count 'blocks of 1000 us')" = $((one + 1)) ] && [ "$(count 'blocks of 2000 us')" = $((two + 1)) ] || { echo "  the DAC was not started once with each size"; return 1; }
    ! grep '^stream' "$1.heard.log" | grep -v ' 0 wrong, 0 silent inside, 0 jumps'
}
buffer() {
    local at; at=$(size)
    send >"$1.log" 2>&1 &
    sleep 4
    python3 -I -c 'import socket, sys
s = socket.socket(socket.AF_UNIX); s.settimeout(5); s.connect(sys.argv[1]); s.sendall(b"rx buffer 300\n"); print("  asked for 300 ms:", s.recv(4096)[:160])' "$top/ask"
    sleep 14
    stop_sender
    judge "$1" "$at" 384000 0
}
small() {   # small <name> <ms>: is the buffer taken, and does music play? Gaps are told, not judged: GitHub's computers stand still for longer than this
    local at; at=$(size)
    send >"$1.log" 2>&1 &
    sleep 4; ask "rx buffer $2" | tee "$1.ask"; sleep 12
    stop_sender
    judge "$1" "$at" 384000 0 && echo "  $2 ms: no gaps" || echo "  $2 ms: with gaps"
    grep -q '"ok": *true' "$1.ask" && awk '/^stream/ { for (i = 2; i <= NF; i++) if ($i ~ /^frames/) n += $(i - 1) } END { exit !(n >= 384000) }' "$1.heard.log"
}
back() { local at; at=$(size); send >"$1.log" 2>&1 & sleep 4; ask "rx buffer 20"; sleep 14; stop_sender; judge "$1" "$at" 384000 0; }
# whole <name> <first byte> <how many> <DAC starts before> <console lines before>: every stream has to be whole, 28800 frames, and the DAC never started again
whole() {
    sleep 3
    ./heard heard.wav 7 "$2" >"$1.heard.log"
    tail -n +$(($5 + 1)) console.txt | tr -d '\r' | grep -aoE 'sound [0-9]+: .*' >"$1.sounds.log"   # with -DSOUNDS: what the receiver says it handed to USB
    sed 's/^/  /' "$1.heard.log"; sed 's/^/  receiver: /' "$1.sounds.log"
    local n said starts=$(($(count 'blocks of') - $4)) ok=0
    n=$(grep -c '^stream.*: from 0, 28800 frames, 0 wrong, 0 silent inside, 0 jumps' "$1.heard.log")
    said=$(grep -c ': 600 ms' "$1.sounds.log")
    echo "  BURSTS $1: $3 sent, $(grep -c '^stream' "$1.heard.log") heard, $n whole; the receiver counted $(wc -l <"$1.sounds.log"), $said of 600 ms; DAC starts $starts"
    [ "$n" = "$3" ] && [ "$(grep -c '^stream' "$1.heard.log")" = "$3" ] && [ $starts = 0 ] || ok=1
    [ ! -s "$1.sounds.log" ] || { [ "$said" = "$3" ] && [ "$(wc -l <"$1.sounds.log")" = "$3" ]; } || ok=1
    # the pauses, ms: recorded (the log has 10 ms steps), and counted by the receiver
    echo "  pauses recorded: $(awk '/^stream/ { t = $3 * 1000; if (n++) printf "%.0f ", t - was; was = t + $7 / 48 }' "$1.heard.log")"
    echo "  pauses counted:  $(awk 'n++ { printf "%s ", $(NF - 3) }' "$1.sounds.log")"
    return $ok
}
bursts() {   # one sender process: the stream opens for each file and closes at its end, 10 times with 0.1 s between and 10 times with 1 s
    local at starts lines; at=$(size); starts=$(count 'blocks of'); lines=$(wc -l <console.txt)
    # the format too: at the player's own first one, 44.1 kHz, which this DAC hasn't got, it never looks at its files
    chrt -f 40 ./eta-send --iface tap0 --udp --device-id-file "$top/pc" --status-socket "$top/ask" --cycle 500 --format S16_LE --rate 48000 --player >"$1.log" 2>&1 &
    sleep 3
    python3 -I -c 'import socket, sys, time
t = time.monotonic()
for pause in [.1] * 10 + [1] * 10:
    s = socket.socket(socket.AF_UNIX); s.settimeout(5); s.connect(sys.argv[1]); s.sendall(b"play files 0\t" + sys.argv[2].encode() + b"\n")
    r = s.recv(4096).decode().strip()
    if "true" not in r: print("  the player:", r)
    t += .6 + pause; time.sleep(max(0, t - time.monotonic()))' "$top/ask" "$top/burst.wav"
    sleep 1; stop_sender
    echo "  the sender opened $(grep -c 'streaming generation' "$1.log") streams"
    whole "$1" "$at" 20 "$starts" "$lines"
}
senders() {   # a new sender process for each burst
    local at starts lines i; at=$(size); starts=$(count 'blocks of'); lines=$(wc -l <console.txt)
    for i in 1 2 3 4 5; do send --seconds 0.6; done >"$1.log" 2>&1
    for i in 1 2 3 4 5; do sleep 1; send --seconds 0.6; done >>"$1.log" 2>&1
    whole "$1" "$at" 10 "$starts" "$lines"
}
step() {   # step <name> <what> <function> [more]: twice at most
    local name=$1 what=$2 how=$3 try ok; shift 3
    for try in 1 2; do
        echo "== $what$([ $try = 2 ] && echo ' (REPEATED: the first try was not clean)')"
        watch "$name"
        "$how" "$name" "$@"; ok=$?
        stalls "$name"
        [ $ok = 0 ] && { echo "  ok"; return; }
        echo "  not clean"
        cp "$name.heard.log" "$name.first.heard.log" 2>/dev/null; cp heard.wav "$name.not-clean.wav" 2>/dev/null
    done
    fail "$what"; tail -5 "$name.log" | cut -c1-200
}

if [ -n "${CORES:-}" ]; then
    good 0 100 || { fail "the receiver never had the DAC playing"; tail -40 console.txt; exit 1; }
    tr -d '\r' <console.txt | grep -a -E '^settings|^layout|^FAIL|not understood'
    sleep 2; at=$(size); lines=$(wc -l <console.txt)
    send --seconds 76 >cores.log 2>&1
    judge cores "$at" 3647000 1 && sound=whole || sound="NOT whole"
    # a count every 10 s: the two in the first 20 s are left out, the next four are the test
    tail -n +$((lines + 1)) console.txt | tr -d '\r' | grep -a -E '^[0-9]+ s: (interrupts|core )' | awk -v what="$CORES" -v sound="$sound" '
        /interrupts\/s/ { n++; next }
        n > 2 && n < 7 { c = $4 + 0; sum[c] += $5; if (!(c in low) || $5 < low[c]) low[c] = $5; if ($5 > top[c]) top[c] = $5; for (i = 8; i < NF; i += 2) { v = $(i + 1) + 0; if ($i == "clock") $i = "clock"; from[c, $i] += v; name[$i] = 1 } if (c > most) most = c; seen[n] = 1 }
        END { for (i in seen) k++; if (k < 4) { print "FAILED: only " k + 0 " counts"; exit 1 }
            printf "RESULT %s; sound %s", what, sound
            for (c = 0; c <= most; c++) { all += sum[c] / k; printf "; core %d %.1f (%.1f to %.1f:", c, sum[c] / k, low[c], top[c]; for (x in name) if (from[c, x] / k >= .1) printf " %s %.1f", x, from[c, x] / k; printf ")" }
            printf "; total %.1f\n", all }' || { bad=1; tail -60 console.txt; }
    exit $bad
fi
if good 0 150; then
    sleep 3
    step minute "a minute of ETA, sends of 0.5 ms, buffer 20 ms" minute
    cp heard.wav minute.wav
    step unplug3 "the DAC unplugged for 3 s" unplug 3
    step unplug30 "the DAC unplugged for 30 s" unplug 30
    step stall "the sender stands still for a second" stall
    step blocks "USB blocks of 1 ms, then automatic, while it plays" blocks
    step small5 "a buffer of 5 ms" small 5
    step small3 "a buffer of 3 ms" small 3
    step back "back to 20 ms" back
    step bursts "20 bursts of 0.6 s, the stream closed and opened between them" bursts
    step senders "10 bursts of 0.6 s, each from a new sender" senders
    step buffer "the buffer set to 300 ms by the sender" buffer
else fail "the receiver never had the DAC playing"; fi
echo "== the receiver's own words"; tr -d '\r' <console.txt | grep -a 'receiver:' | tail -40
sleep 2; monitor quit; wait $vm
kill -0 $vm 2>/dev/null && fail "the emulator did not stop"
echo "== RESULTS.TXT"   # by the computer's own FAT: mtools refuses a card that was never unmounted
mkdir -p sd; mount -t vfat -o loop,ro,offset=1048576 sd.img sd; cat sd/RESULTS.TXT | tr -d '\r' >card.log; cat card.log
[ -s card.log ] || { fail "no RESULTS.TXT on the card"; ls -la sd; }
umount sd
# Every start of the DAC took 48 pages for good once. There are at least five after the first reading; what one start needs may still be added.
awk -F'spare-dma-pages:' 'NF>1{n++; if(n==1)a=$2+0; b=$2+0} END{print "DMA pages kept spare: first "a", last "b", readings "n; exit !(n>2 && a>0 && b-a<100)}' card.log || fail "memory for USB grows"
grep -aE 'lock order reversal|^panic|KDB: (enter|stack)' console.txt && fail "the kernel complained"
[ $bad = 0 ] && echo "ok ETA's own sender" || { echo "--- console"; tail -80 console.txt; }
exit $bad
