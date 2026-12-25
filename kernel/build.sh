#!/bin/sh
# build.sh BETA|FULL|CHECK|WRAP|WRAPBAD|CARD|CARDCHECK|MUSIC|MUSICCHECK|TRY|UPDATE|LIVE: builds the kernel with the system inside it, starts it in the emulator and reports. For GitHub's Ubuntu 24.04.   SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")/.."
top=$PWD name=$1 conf=$1 first=init
case $name in CARD*) first=card;; MUSIC*) first=music; esac
case $name in WRAP*) conf=BETA;; TRY) conf=MUSIC first=try;; UPDATE|LIVE) conf=MUSIC first=music; esac
sudo apt-get update -qq
sudo apt-get install -y -qq --no-install-recommends bmake libarchive-dev clang-18 lld-18 llvm-18 makefs mtools dosfstools qemu-system-arm ipxe-qemu xz-utils >/dev/null
sha=3eb35a58c777061124012cd868fda7e47771c022   # releng/15.1, 15.1-p8
(git init -q src && cd src && git fetch -q --depth 1 https://github.com/freebsd/freebsd-src $sha && git checkout -q FETCH_HEAD)
mkdir -p base root/dev root/sbin root/card root/std
curl -sfL --retry 3 -o base.txz https://download.freebsd.org/releases/arm64/aarch64/15.1-RELEASE/base.txz
echo "5b7a46a0abfbe23a1d4454b5600e2efcfce16b705bc7e9c851c37470c035ef98  base.txz" | sha256sum -c
tar -xJf base.txz -C base ./usr/include ./usr/lib ./lib
# the quickest of 12 ways: docs/results/2026-12-24-compilers
e=eta-update
sign="-Ieta-update/common -Ilyte-os/eta-protocol/common -I$e/third_party/monocypher -I$e/third_party/sha-2 $e/common/eta_update.c $e/third_party/monocypher/monocypher.c $e/third_party/monocypher/monocypher-ed25519.c $e/third_party/sha-2/sha-256.c rx/update_check.c"
cc="clang-18 --target=aarch64-unknown-freebsd15.1 --sysroot=$top/base -fuse-ld=lld-18 -O2 -mcpu=cortex-a72+nocrypto -flto -Wall -Wextra -static -Iusbtest"
patch -d lyte-os -p1 <eta-update/lyte-os.patch
version=$(cat VERSION)
keys="-DUPDATE_KEYS=$(grep -v '^#' kernel/update-keys | sed 's/../0x&,/g; s/^/{/; s/$/},/' | tr -d '\n')"
[ $name != UPDATE ] || {   # a key only for this test: made here, and gone with this computer
    gcc -O2 -std=c11 $sign -DVERSION='""' eta-update/tools/eta-mkupdate.c -o mkupdate
    (umask 077; od -An -N32 -tx1 /dev/urandom | tr -d ' \n' >test.key); keys="-DUPDATE_KEYS={$(./mkupdate --public --key-fd 3 3<test.key | sed 's/../0x&,/g')}"; }
programs() {   # programs <version>
    sign_="$sign $keys -DVERSION=\"$1\""
    case $first in music) $cc kernel/music.c $sign_ -lmd -o root/sbin/init;; *) $cc kernel/$first.c -lmd -o root/sbin/init; esac
    [ $first != music ] || $cc $sign_ ${DEFS-} rx/main.c rx/usb.c rx/net.c rx/update.c lyte-os/rx/eta.c $p/eta_proto.c $p/eta_timeline.c usb_dac.o -lm -o root/receiver
}
p=lyte-os/eta-protocol/common
$cc -Dioctl=dac_ioctl -c eta-usb/usb_dac.c -o usb_dac.o
$cc usbtest/usbplay.c usb_dac.o -lm -o root/play
[ $first != music ] || rm root/play
[ $name != LIVE ] || { DEFS=-DSOUNDS programs 1.2.0-beta.2; llvm-strip-18 root/sbin/init root/receiver; makefs -t ffs -B little newer.img root; }   # first, for its size
programs "$version"
llvm-strip-18 $(find root -type f)
makefs -t ffs -B little root.img root
[ $name != LIVE ] || {   # the same size for both, so that one can take the other's place in the finished kernel
    n=$(($(stat -c %s newer.img) > $(stat -c %s root.img) ? $(stat -c %s newer.img) : $(stat -c %s root.img))); makefs -t ffs -B little -s $n root.img root
    mv root first; mkdir -p root/dev root/sbin root/card root/std; DEFS=-DSOUNDS programs 1.2.0-beta.2; llvm-strip-18 root/sbin/init root/receiver
    makefs -t ffs -B little -s $n newer.img root; mv root second; mv first root; }
ls -l root.img $(find root -type f)
# FreeBSD includes this only with KTRACE, but needs it always
sed -i 's|^#include <sys/ktr.h>|&\n#include <sys/uio.h>|' src/sys/kern/subr_syscall.c; grep -q '^#include <sys/uio.h>' src/sys/kern/subr_syscall.c
for f in kernel/*.patch; do patch -d src -p1 <"$f"; done
# WRAP: the clock's counter starts over every 0.13 s, not every 69. WRAPBAD: and nobody winds the clock during its check, which then has to fail.
case $name in WRAP*) sed -i 's/\.tc_counter_mask   = ~0u,/.tc_counter_mask = 0x7fffff,/' src/sys/arm/arm/generic_timer.c; grep -q 0x7fffff src/sys/arm/arm/generic_timer.c; esac
case $name in WRAPBAD) sed -i 's/if (count >= tc_tick) {/if (count >= tc_tick \&\& !lazy) {/; s/^static void tc_windup(struct bintime \*new_boottimebin);/&\nstatic int lazy;\nSYSCTL_INT(_kern_timecounter, OID_AUTO, lazy, CTLFLAG_RW, \&lazy, 0, "Break the clock");/' src/sys/kern/kern_tc.c
    [ "$(grep -c lazy src/sys/kern/kern_tc.c)" = 3 ]; esac
cp kernel/BETA kernel/FULL kernel/CHECK kernel/CARD kernel/MUSIC src/sys/arm64/conf/
sed "s/BETA$/CHECK/; s/^ident.*/ident CARDCHECK/" kernel/CARD > src/sys/arm64/conf/CARDCHECK; grep -q "CHECK$" src/sys/arm64/conf/CARDCHECK
sed "s/CARD$/CARDCHECK/; s/^ident.*/ident MUSICCHECK/" kernel/MUSIC > src/sys/arm64/conf/MUSICCHECK; grep -q "CARDCHECK$" src/sys/arm64/conf/MUSICCHECK
export MAKEOBJDIRPREFIX="$top/obj"; mkdir -p obj; cd src
m() { ./tools/build/make.py --cross-bindir=/usr/lib/llvm-18/bin TARGET=arm64 TARGET_ARCH=aarch64 KERNCONF="$conf" NO_MODULES=yes WITH_KERNEL_BIN=1 MFS_IMAGE="$top/root.img" WERROR=-Wno-error -s -j"$(nproc)" "$@"; }
m kernel-toolchain >"$top/toolchain.txt" 2>&1 || { tail -50 "$top/toolchain.txt"; exit 1; }
m -k buildkernel >"$top/build.txt" 2>&1 || { grep -nE 'error|undefined|not found|unknown' "$top/build.txt" | head -60; tail -30 "$top/build.txt"; exit 1; }
cd "$top"
case $name in MUSIC*) cat $(find obj -path "*/$name/Makefile") | grep '^COPTFLAGS=.*cortex-a72'; esac   # it was really built for it
k=$(find obj -name kernel.bin | head -1); cp "$k" kernel.bin; cp "${k%.bin}" kernel.elf
[ $name != TRY ] || exit 0   # its card: make-two-places.sh, try-test.sh
[ $name != LIVE ] || { python3 -c 'k, a, b = (open(f, "rb").read() for f in ("kernel.elf", "root.img", "newer.img")); assert len(a) == len(b) and k.count(a) == 1; open("newer.elf", "wb").write(k.replace(a, b))'; exit 0; }
[ $name != UPDATE ] || {   # the same kernel with a newer version inside. The rest: update-test.sh
    mv root.img first.img; programs 1.99.0-beta.1; llvm-strip-18 root/sbin/init root/receiver
    makefs -t ffs -B little -s "$(stat -c %s first.img)" root.img root
    python3 -c 'k, a, b = (open(f, "rb").read() for f in ("kernel.elf", "first.img", "root.img")); assert len(a) == len(b) and k.count(a) == 1; open("newer.elf", "wb").write(k.replace(a, b))'
    ./mkupdate --system beta-os --board pi4 --version 1.99.0-beta.1 --key-fd 3 newer.elf newer.update 3<test.key
    ./mkupdate --system beta-os --board pi4 --version 1.0.0 --key-fd 3 kernel.elf older.update 3<test.key
    rm test.key; exit 0; }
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
