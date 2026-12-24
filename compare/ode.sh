#!/bin/sh
# ODE's published Pi 4 system in Pure mode, on its quiet kernel: before Hi-Fi has stopped the rest, and after.   SPDX-License-Identifier: MIT
. "$(dirname "$0")/lib.sh"
programs
[ -f ode.img.xz ] || curl -sfL --retry 3 -o ode.img.xz https://github.com/etaaudio/open-design-endpoint-gentoo/releases/download/v0.3.1-beta.2/ode-rpi4-v0.3.1-beta.2.img.xz
echo "ae7c397e293103e0ba8a40426d41aeddc479c42c666848c1ca904d157b2a05a0  ode.img.xz" | sha256sum -c
xz -dkf -T0 ode.img.xz
disk=$(sudo_ losetup -Pf --show ode.img)
mkdir -p boot data
sudo_ mount -o ro "${disk}p1" boot; sudo_ mount "${disk}p3" data
cp boot/a/initramfs8 initrd
# what choosing Pure on ETA's page saves (web/features/etamode.py), and the test, as saved settings
mkdir -p s/etc/rpi-audio s/etc/local.d s/etc/test
echo '{"mode": "pure"}' >s/etc/rpi-audio/pure.json
echo '{"governor": "", "cores": 4, "isolated": "2-3", "irq_core": "", "usb_bundle": "", "affinity": {}}' >s/etc/rpi-audio/performance.json
cp ints play s/etc/test/
cat >s/etc/test/run <<'T'
up() { cut -d. -f1 /proc/uptime; }
now() {   # $1: what this is
    echo "programs: $(for p in /proc/[0-9]*; do tr '\0' ' ' <$p/cmdline; echo; done 2>/dev/null | grep -c .)"; for p in /proc/[0-9]*; do tr '\0' ' ' <$p/cmdline 2>/dev/null | cut -c1-90; echo; done | grep .
    /etc/test/ints -1 "$1, ETA waiting for music" sleep 30
    rc-service --nodeps eta-rx stop
    /etc/test/ints 3 "$1, playing" /etc/test/play -e -w -n 5 -s 10
    rc-service --nodeps eta-rx start
}
while [ "$(up)" -lt 90 ]; do sleep 1; done
echo "#### $(uname -r)"; cat /proc/cmdline; cat /run/ode-hifi/timer.json; echo
now "Pure"
while ! grep -q stopped /run/ode-hifi/timer.json; do [ "$(up)" -lt 700 ] || { echo "Hi-Fi never came"; break; }; sleep 2; done
echo "at $(up) s:"; cat /run/ode-hifi/timer.json; echo
sleep 80   # its own count
cat /etc/rpi-audio/hifi-last.json; echo
now "Pure and Hi-Fi"
echo THE END
T
printf '#!/bin/sh\nsetsid sh /etc/test/run </dev/null >/dev/console 2>&1 &\n' >s/etc/local.d/test.start
chmod -R u=rwX,go=rX s; chmod 755 s/etc/local.d/test.start s/etc/test/ints s/etc/test/play
sudo_ tar --owner=0 --group=0 --numeric-owner -cf data/persist.tar -C s etc
sudo_ umount boot data; sudo_ losetup -d "$disk"
pi 1100 log -smp 4 -m 2048 -nic user,model=virtio-net-pci -drive if=none,id=d,file=ode.img,format=raw -device virtio-blk-pci,drive=d -kernel Image -initrd initrd \
    -append "console=ttyAMA0 ode.system=LABEL=ODE_SYSTEM ode.data=LABEL=ODE_DATA rootwait ode.slot=a isolcpus=2-3 nohz_full=2-3 rcu_nocbs=2-3 loglevel=4"
tr -d '\r' <log | sed -n '/^####/,$p' | tee results.txt
[ -s results.txt ]
