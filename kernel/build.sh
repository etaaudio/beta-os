#!/bin/sh
# build.sh BETA|FULL|CHECK|WRAP|WRAPBAD|CARD|CARDCHECK|MUSIC|MUSICCHECK|MUSICO2|MUSICO3: builds the kernel with the system inside it, starts it in the emulator and reports. For GitHub's Ubuntu 24.04.   SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")/.."
top=$PWD name=$1 conf=$1 first=init
case $name in CARD*) first=card;; MUSIC*) first=music; esac
case $name in WRAP*) conf=BETA; esac
sudo apt-get update -qq
sudo apt-get install -y -qq --no-install-recommends bmake libarchive-dev clang-18 lld-18 llvm-18 makefs mtools dosfstools qemu-system-arm ipxe-qemu xz-utils >/dev/null
sha=3eb35a58c777061124012cd868fda7e47771c022   # releng/15.1, 15.1-p8
(git init -q src && cd src && git fetch -q --depth 1 https://github.com/freebsd/freebsd-src $sha && git checkout -q FETCH_HEAD)
mkdir -p base root/dev root/sbin root/card root/std
curl -sfL --retry 3 -o base.txz https://download.freebsd.org/releases/arm64/aarch64/15.1-RELEASE/base.txz
echo "5b7a46a0abfbe23a1d4454b5600e2efcfce16b705bc7e9c851c37470c035ef98  base.txz" | sha256sum -c
tar -xJf base.txz -C base ./usr/include ./usr/lib ./lib
# the quickest of 12 ways: docs/results/2026-12-24-compilers
cc="clang-18 --target=aarch64-unknown-freebsd15.1 --sysroot=$top/base -fuse-ld=lld-18 -O2 -mcpu=cortex-a72+nocrypto -flto -Wall -Wextra -static -Iusbtest"
$cc kernel/$first.c -o root/sbin/init
$cc -Dioctl=dac_ioctl -c eta-usb/usb_dac.c -o usb_dac.o
$cc usbtest/usbplay.c usb_dac.o -lm -o root/play
case $name in MUSIC*)
    rm root/play; p=lyte-os/eta-protocol/common
    $cc -I$p rx/main.c rx/usb.c rx/net.c lyte-os/rx/eta.c $p/eta_proto.c $p/eta_timeline.c usb_dac.o -lm -o root/receiver
esac
llvm-strip-18 $(find root -type f)
makefs -t ffs -B little root.img root
ls -l root.img $(find root -type f)
# FreeBSD includes this only with KTRACE, but needs it always
sed -i 's|^#include <sys/ktr.h>|&\n#include <sys/uio.h>|' src/sys/kern/subr_syscall.c; grep -q '^#include <sys/uio.h>' src/sys/kern/subr_syscall.c
for p in kernel/*.patch; do patch -d src -p1 <"$p"; done
# WRAP: the clock's counter starts over every 0.13 s, not every 69. WRAPBAD: and nobody winds the clock during its check, which then has to fail.
case $name in WRAP*) sed -i 's/\.tc_counter_mask   = ~0u,/.tc_counter_mask = 0x7fffff,/' src/sys/arm/arm/generic_timer.c; grep -q 0x7fffff src/sys/arm/arm/generic_timer.c; esac
case $name in WRAPBAD) sed -i 's/if (count >= tc_tick) {/if (count >= tc_tick \&\& !lazy) {/; s/^static void tc_windup(struct bintime \*new_boottimebin);/&\nstatic int lazy;\nSYSCTL_INT(_kern_timecounter, OID_AUTO, lazy, CTLFLAG_RW, \&lazy, 0, "Break the clock");/' src/sys/kern/kern_tc.c
    [ "$(grep -c lazy src/sys/kern/kern_tc.c)" = 3 ]; esac
cp kernel/BETA kernel/FULL kernel/CHECK kernel/CARD kernel/MUSIC src/sys/arm64/conf/
sed "s/BETA$/CHECK/; s/^ident.*/ident CARDCHECK/" kernel/CARD > src/sys/arm64/conf/CARDCHECK; grep -q "CHECK$" src/sys/arm64/conf/CARDCHECK
sed "s/CARD$/CARDCHECK/; s/^ident.*/ident MUSICCHECK/" kernel/MUSIC > src/sys/arm64/conf/MUSICCHECK; grep -q "CARDCHECK$" src/sys/arm64/conf/MUSICCHECK
# the same kernel, built for the Pi 4's processor, which has no crypto instructions
for o in 2 3; do { sed "s/^ident.*/ident MUSICO$o/" kernel/MUSIC; echo "makeoptions COPTFLAGS=\"-O$o -pipe -mcpu=cortex-a72+nocrypto\""; } > src/sys/arm64/conf/MUSICO$o; done
export MAKEOBJDIRPREFIX="$top/obj"; mkdir -p obj; cd src
m() { ./tools/build/make.py --cross-bindir=/usr/lib/llvm-18/bin TARGET=arm64 TARGET_ARCH=aarch64 KERNCONF="$conf" NO_MODULES=yes WITH_KERNEL_BIN=1 MFS_IMAGE="$top/root.img" WERROR=-Wno-error -s -j"$(nproc)" "$@"; }
m kernel-toolchain >"$top/toolchain.txt" 2>&1 || { tail -50 "$top/toolchain.txt"; exit 1; }
m -k buildkernel >"$top/build.txt" 2>&1 || { grep -nE 'error|undefined|not found|unknown' "$top/build.txt" | head -60; tail -30 "$top/build.txt"; exit 1; }
cd "$top"
case $name in MUSICO*) cat $(find obj -path "*/$name/Makefile") | grep '^COPTFLAGS=.*cortex-a72'; esac   # it was really built for it
k=$(find obj -name kernel.bin | head -1); cp "$k" kernel.bin; cp "${k%.bin}" kernel.elf
sd_card() { truncate -s 64M sd.img; echo "2048,,c" | sfdisk -q sd.img; mkfs.vfat -F 16 --offset 2048 sd.img $((63 * 1024)) >/dev/null; }
# does it start on an emulated Pi 4? That one has no USB and no network. Only to look at.
pi4() {
    curl -sfL --retry 3 -o pi4.dtb https://github.com/raspberrypi/firmware/raw/stable/boot/bcm2711-rpi-4-b.dtb &&
        docker run --rm -v "$top:/w" -w /w debian:trixie sh -c 'apt-get -qq update >/dev/null; apt-get -qq install -y qemu-system-arm >/dev/null 2>&1; timeout 120 qemu-system-aarch64 -M raspi4b -display none -monitor none -serial file:pi4.txt -drive if=sd,format=raw,file=sd.img -dtb pi4.dtb -kernel kernel.bin; true' || true
    echo "--- emulated Pi 4"; tail -60 pi4.txt || true
}
case $name in MUSIC*)
    sd_card
    { echo "$name: kernel with the system inside $(($(stat -c %s kernel.bin) / 1024)) KB"; sudo bash kernel/music-test.sh 2>&1 || echo "MUSIC TEST FAILED"; } | tee results.txt
    sudo chown -R "$(id -u)" ./*.wav ./*.log sd.img console.txt 2>/dev/null || true
    [ "$name" != MUSIC ] || pi4
    ! grep -q '^MUSIC TEST FAILED' results.txt; exit;;
esac
case $name in CARD*)
    # the test card in the emulator: an SD card, and a DAC that is unplugged twice
    sd_card
    : > console.txt
    timeout 900 qemu-system-aarch64 -M virt -cpu cortex-a72 -smp 4 -m 1024 -display none -monitor unix:monitor,server=on,wait=off -nic none -audiodev none,id=a \
        -drive id=sd,if=none,format=raw,file=sd.img -device sdhci-pci -device sd-card,drive=sd \
        -device qemu-xhci -device usb-audio,audiodev=a,id=dac -serial file:console.txt -kernel kernel.bin & vm=$!
    sleep 2; timeout 900 python3 kernel/plug.py console.txt monitor & wait $vm || true
    { echo "$name: kernel with the system inside $(($(stat -c %s kernel.bin) / 1024)) KB"; mtype -i sd.img@@1M ::RESULTS.TXT | tr -d '\r'; } | tee results.txt
    pi4
    grep -q '^THE END' results.txt || { echo "--- console"; tail -80 console.txt; exit 1; }
    ! grep -E 'lock order reversal|^panic|KDB: (enter|stack)' console.txt || exit 1
    ! grep -E '^(STUCK|FAIL can|FAIL no (such|DAC|memory))|nobody pulled' results.txt || exit 1
    [ "$(grep -c '^SOUND IS BACK' results.txt)" = 2 ]; exit;;
esac
timeout 600 qemu-system-aarch64 -M virt -cpu cortex-a72 -smp 4 -m 1024 -display none -monitor none -nic none -audiodev none,id=a \
    -device qemu-xhci -device usb-audio,audiodev=a -serial file:console.txt -kernel kernel.bin || true
{ echo "$name: kernel with the system inside $(($(stat -c %s kernel.bin) / 1024)) KB, of that the system $(($(stat -c %s root.img) / 1024)) KB"
  tr -d '\r' <console.txt | sed -n '/^####/,$p'; } | tee results.txt
grep -q '^THE END' results.txt || { echo "--- console"; tail -80 console.txt; exit 1; }
! grep -E 'lock order reversal|^panic|KDB: (enter|stack)' console.txt || exit 1
case $name in WRAPBAD) grep -q '^CLOCK WRONG' results.txt;; *) ! grep -q '^CLOCK WRONG' results.txt; esac
