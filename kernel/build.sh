#!/bin/sh
# build.sh BETA|FULL: builds the kernel with the system inside it, starts it in the emulator and reports. For GitHub's Ubuntu 24.04.   SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")/.."
top=$PWD conf=$1
sudo apt-get update -qq
sudo apt-get install -y -qq --no-install-recommends bmake libarchive-dev clang-18 lld-18 llvm-18 makefs qemu-system-arm ipxe-qemu xz-utils >/dev/null
sha=3eb35a58c777061124012cd868fda7e47771c022   # releng/15.1, 15.1-p8
(git init -q src && cd src && git fetch -q --depth 1 https://github.com/freebsd/freebsd-src $sha && git checkout -q FETCH_HEAD)
mkdir -p base root/dev root/sbin
curl -sfL --retry 3 -o base.txz https://download.freebsd.org/releases/arm64/aarch64/15.1-RELEASE/base.txz
echo "5b7a46a0abfbe23a1d4454b5600e2efcfce16b705bc7e9c851c37470c035ef98  base.txz" | sha256sum -c
tar -xJf base.txz -C base ./usr/include ./usr/lib ./lib
cc="clang-18 --target=aarch64-unknown-freebsd15.1 --sysroot=$top/base -fuse-ld=lld-18 -O2 -Wall -Wextra -static -Iusbtest"
$cc kernel/init.c -o root/sbin/init
$cc -Dioctl=dac_ioctl -c eta-usb/usb_dac.c -o usb_dac.o
$cc usbtest/usbplay.c usb_dac.o -lm -o root/play
llvm-strip-18 root/sbin/init root/play
makefs -t ffs -B little -o version=2 root.img root
ls -l root.img root/play root/sbin/init
# FreeBSD includes this only with KTRACE, but needs it always
sed -i 's|^#include <sys/ktr.h>|&\n#include <sys/uio.h>|' src/sys/kern/subr_syscall.c; grep -q '^#include <sys/uio.h>' src/sys/kern/subr_syscall.c
cp kernel/BETA kernel/FULL src/sys/arm64/conf/
export MAKEOBJDIRPREFIX="$top/obj"; mkdir -p obj; cd src
m() { ./tools/build/make.py --cross-bindir=/usr/lib/llvm-18/bin TARGET=arm64 TARGET_ARCH=aarch64 KERNCONF="$conf" NO_MODULES=yes WITH_KERNEL_BIN=1 MFS_IMAGE="$top/root.img" WERROR=-Wno-error -s -j"$(nproc)" "$@"; }
m kernel-toolchain >"$top/toolchain.txt" 2>&1 || { tail -50 "$top/toolchain.txt"; exit 1; }
m -k buildkernel >"$top/build.txt" 2>&1 || { grep -nE 'error|undefined|not found|unknown' "$top/build.txt" | head -60; tail -30 "$top/build.txt"; exit 1; }
cd "$top"
k=$(find obj -name kernel.bin | head -1); cp "$k" kernel.bin
timeout 240 qemu-system-aarch64 -M virt -cpu cortex-a72 -smp 4 -m 1024 -display none -monitor none -nic none -audiodev none,id=a \
    -device qemu-xhci -device usb-audio,audiodev=a -serial file:console.txt -kernel kernel.bin || true
{ echo "$conf: kernel with the system inside $(($(stat -c %s kernel.bin) / 1024)) KB, of that the system $(($(stat -c %s root.img) / 1024)) KB"
  tr -d '\r' <console.txt | sed -n '/^####/,$p'; } | tee results.txt
grep -q '^THE END' results.txt || { echo "--- console"; tail -80 console.txt; exit 1; }
