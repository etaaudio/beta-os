# Shared by the scripts here. Arm Linux with qemu; the emulator runs the Pi's kind of processor, slower than a Pi.   SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")/.."
sudo_() { if [ "$(id -u)" = 0 ]; then "$@"; else sudo "$@"; fi; }
programs() {   # static, so they run on any system here
    gcc -std=gnu11 -O2 -Wall -Wextra -Werror -static compare/ints.c -o ints
    gcc -std=gnu11 -O2 -Wall -Wextra -static -Iusbtest usbtest/usbplay.c eta-usb/usb_dac.c -lm -o play
}
pi() {   # pi SECONDS LOG qemu options...: until the log says THE END
    s=$1 log=$2; shift 2; rm -f "$log"
    qemu-system-aarch64 -M virt -cpu cortex-a72 -display none -monitor none -audiodev none,id=a -device qemu-xhci -device usb-audio,audiodev=a -serial "file:$log" "$@" & vm=$!
    n=0; until grep -aq '^THE END' "$log" 2>/dev/null; do n=$((n + 1)); [ $n -lt "$s" ] && kill -0 $vm 2>/dev/null || break; sleep 1; done
    kill $vm 2>/dev/null || true; wait $vm 2>/dev/null || true
    grep -aq '^THE END' "$log" || { tail -60 "$log"; echo "the emulator didn't get to the end"; exit 1; }
}
