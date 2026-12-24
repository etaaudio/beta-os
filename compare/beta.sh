#!/bin/sh
# FreeBSD for Arm as it comes, with the card's settings: what βETA OS starts from.   SPDX-License-Identifier: MIT
. "$(dirname "$0")/lib.sh"
f=https://download.freebsd.org/releases/CI-IMAGES/15.1-RELEASE/aarch64/Latest
n=FreeBSD-15.1-RELEASE-arm64-aarch64-BASIC-CI-ufs.raw.xz
[ -f arm.raw.xz ] || curl -sfL --retry 3 -o arm.raw.xz "$f/$n"
echo "69f5009497ea4e550910f4f71d13fd56c468e6a5df492c8117df7116c7118820  arm.raw.xz" | sha256sum -c
xz -dkf -T0 arm.raw.xz
on() { ssh -q -p 2222 -o BatchMode=yes -o ConnectTimeout=20 -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null root@127.0.0.1 "$@"; }
up() { n=0; until on true; do n=$((n + 1)); [ $n -lt 90 ] || { tail -40 console.txt; echo "FreeBSD didn't start"; exit 1; }; sleep 5; done; }
qemu-system-aarch64 -M virt -cpu cortex-a72 -smp 4 -m 2048 -display none -bios /usr/share/qemu-efi-aarch64/QEMU_EFI.fd -serial file:console.txt -monitor none \
    -drive if=virtio,file=arm.raw,format=raw -nic user,model=virtio-net-pci,hostfwd=tcp:127.0.0.1:2222-:22 -audiodev none,id=a -device qemu-xhci -device usb-audio,audiodev=a &
vm=$!
trap 'kill $vm 2>/dev/null || true' EXIT
up
tar -cf - usbtest eta-usb | on 'mkdir -p /root/b && tar -xf - -C /root/b'
on "printf 'kern.hz=100\nhint.uaudio.0.disabled=1\n' >>/boot/loader.conf && make -C /root/b/usbtest && sync"
on 'shutdown -r now' || true
sleep 30; up; sleep 60
on 'uname -r; sysctl kern.hz hw.ncpu; echo "programs: $(ps -axo vsz= | awk "\$1 > 0" | wc -l)"
cd /root/b/usbtest
echo "== at rest"; vmstat -i >/tmp/a; sleep 30; vmstat -i >/tmp/b; awk "{ k = \"\"; for (i = 1; i < NF - 1; i++) k = k \$i } NR == FNR { a[k] = \$(NF-1); next } { r = (\$(NF-1) - a[k]) / 30; if (r >= .3) printf \"%s %.1f\n\", \$0, r }" /tmp/a /tmp/b
for r in 1 2 3; do
  echo "== sleeping"; ./usbplay -e -n 5 -s 10 || true
  echo "== busy, on core 1"; cpuset -l 1 ./usbplay -e -w -n 5 -s 10 || true
done; echo THE END' | tee results.txt
grep -q '^THE END' results.txt
