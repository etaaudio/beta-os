#!/bin/sh
# GitHub's run of test 1: builds usbplay on FreeBSD in an emulator, runs the card's script, checks the answers and the recorded tone.
# Needs Linux with KVM and qemu. An emulator proves nothing about a real DAC or a Pi.   SPDX-License-Identifier: MIT
set -eu
f=FreeBSD-15.1-RELEASE-amd64-BASIC-CI-ufs.raw.xz
sum=908e735f18ba192eaf48c2703b549225c9b96e74e3784bd9278c7120b4139962
[ -f freebsd.raw.xz ] || curl -sfL --retry 3 -o freebsd.raw.xz "https://download.freebsd.org/releases/CI-IMAGES/15.1-RELEASE/amd64/Latest/$f"
echo "$sum  freebsd.raw.xz" | sha256sum -c
xz -dkf -T0 freebsd.raw.xz
[ -w /dev/kvm ] || sudo chmod 666 /dev/kvm
qemu-system-x86_64 -accel kvm -cpu host -smp 2 -m 2048 -display none -serial file:console.txt -drive if=virtio,file=freebsd.raw,format=raw \
    -nic user,model=virtio-net-pci,hostfwd=tcp:127.0.0.1:2222-:22 -audiodev wav,id=a,path=heard.wav,out.frequency=48000 -device qemu-xhci -monitor unix:monitor,server=on,wait=off &
vm=$!
trap 'kill $vm 2>/dev/null || true' EXIT
# this image lets root in without a password; only this machine can reach it
on() { ssh -q -p 2222 -o BatchMode=yes -o ConnectTimeout=5 -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null root@127.0.0.1 "$@"; }
n=0; until on true; do n=$((n + 1)); [ $n -lt 60 ] || { tail -40 console.txt; echo "FreeBSD didn't start"; exit 1; }; sleep 2; done
tar -cf - usbtest eta-usb | on 'mkdir -p /root/b /boot/efi /usr/local/bin && tar -xf - -C /root/b'
# as on the card (/boot/loader.conf): FreeBSD's own sound driver keeps off the DAC, or it turns it down. Then the DAC is plugged in.
on 'kenv hint.uaudio.0.disabled=1'
python3 -c 'import socket, time; s = socket.socket(socket.AF_UNIX); s.connect("monitor"); s.sendall(b"device_add usb-audio,audiodev=a\n"); time.sleep(3)'
on 'make -C /root/b/usbtest && cp /root/b/usbtest/usbplay /usr/local/bin/ && sh /root/b/usbtest/rc.local'
on 'cat /boot/efi/RESULTS.TXT' > results.txt
kill $vm; wait $vm || true
cat results.txt
echo "$(grep -c '^OK$' results.txt || true) of 6 settings came out clean"
# only the safe preset, the first one, decides; the others are there to learn from
sed -n '/^== -t -n 5 /,/^$/p' results.txt | grep -q '^OK$' || { echo "the safe preset failed"; exit 1; }
python3 usbtest/tone.py heard.wav
