#!/bin/sh
# kernel.sh lyte|ode: that system's kernel from its own settings, plus what QEMU's "virt" machine needs, as ./Image.   SPDX-License-Identifier: MIT
. "$(dirname "$0")/lib.sh"
top=$PWD who=$1
[ ! -f Image ] || exit 0
sudo_ apt-get update -qq
sudo_ apt-get install -y -qq --no-install-recommends build-essential bison flex bc libssl-dev libelf-dev python3 clang lld llvm squashfs-tools zstd xz-utils >/dev/null
git clone -q https://github.com/etaaudio/lyte-os && git -C lyte-os checkout -q b4a0b4e
sha=$(sed -n 's/^LINUX=\([0-9a-f]*\).*/\1/p' lyte-os/build.sh)
git init -q linux && cd linux && git fetch -q --depth 1 https://github.com/raspberrypi/linux "$sha" && git checkout -q FETCH_HEAD
if [ "$who" = lyte ]; then
    make="make -s LLVM=1"
    for p in ../lyte-os/kernel/*.patch; do patch -p1 --batch --forward <"$p"; done
    { grep -v INITRAMFS_SOURCE ../lyte-os/kernel/lyte.config; echo CONFIG_PCI_HOST_GENERIC=y; } >want
    $make KCONFIG_ALLCONFIG=want allnoconfig
    must="PCI_HOST_GENERIC LTO_CLANG_FULL HZ_100 NO_HZ_FULL PREEMPT"
else   # the settings its own published quiet kernel was built with
    make="make -s KCFLAGS=-mcpu=cortex-a72"
    curl -sfL --retry 3 -o quiet.tar https://github.com/etaaudio/open-design-endpoint-gentoo/releases/download/v0.3.1-beta.2/ode-rpi4-kernel-quiet.tar
    echo "5b6ef5757f35ecf520aa7d4c4c571e6ad22b684a9d8d324a206f03cbb5b026da  quiet.tar" | sha256sum -c
    mkdir q && tar xf quiet.tar -C q && unsquashfs -q -n -d q/m q/modules.sqfs >/dev/null
    f=$(find q/m -name 'configs.ko*'); cp "$f" q/; f=q/$(basename "$f")   # it carries the settings it was built with
    case $f in *.xz) xz -d "$f"; f=${f%.xz} ;; *.zst) zstd -q -d "$f"; f=${f%.zst} ;; *.gz) gzip -d "$f"; f=${f%.gz} ;; esac
    ./scripts/extract-ikconfig "$f" >.config
    echo "published: $(cat q/kernel.release)"
    cp .config shipped
    for o in PCI_HOST_GENERIC VIRTIO VIRTIO_PCI VIRTIO_MMIO VIRTIO_BLK VIRTIO_NET BLK_DEV_LOOP SQUASHFS OVERLAY_FS EXT4_FS VFAT_FS; do ./scripts/config --enable $o; done
    $make olddefconfig
    diff shipped .config | grep '^[<>] CONFIG' | head -60 || true
    must="PCI_HOST_GENERIC VIRTIO_BLK SQUASHFS OVERLAY_FS PREEMPT_RT HZ_100 NO_HZ_FULL"
fi
for o in $must; do grep -qx "CONFIG_$o=y" .config || { echo "not as wanted: $o"; exit 1; }; done
$make -j"$(nproc)" Image
echo "built: $(make -s kernelrelease) from $sha"
cp arch/arm64/boot/Image "$top/Image"
gcc -O2 -o "$top/gen_init_cpio" usr/gen_init_cpio.c
