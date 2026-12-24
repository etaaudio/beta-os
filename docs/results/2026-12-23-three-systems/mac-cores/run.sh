# five set-ups by turns, three rounds, each in another order
cd /private/tmp/claude-502/s/799293921044/scratchpad/cores
typeset -A L; L=(1 "maxcpus=1" 2 "maxcpus=2" 2own "maxcpus=2 isolcpus=1 nohz_full=1" 4 "maxcpus=4" 4own "maxcpus=4 isolcpus=1 nohz_full=1")
for r in ${@:-1 2 3}; do case $r in 1) o=(1 2 2own 4 4own);; 2) o=(4own 4 2own 2 1);; *) o=(2own 1 4own 2 4);; esac
 for c in $o; do g=$c-$r.log; rm -f $g
  qemu-system-aarch64 -M virt -accel hvf -cpu host -smp 4 -m 1024 -display none -monitor none -nic none -audiodev none,id=a -device qemu-xhci -device usb-audio,audiodev=a -kernel ../cmp-os/Image -initrd i.cpio -append "$L[$c] usbcore.autosuspend=-1 console=ttyAMA0 loglevel=4" -serial file:$g >/dev/null 2>&1 & p=$!
  for i in $(seq 90); do grep -aq 'THE END' $g 2>/dev/null && break; sleep 1; done; kill $p 2>/dev/null; wait $p 2>/dev/null
  echo "$c round $r: $(grep -ac '^OK' $g) of 4 clean, load $(sysctl -n vm.loadavg)"
 done; done; echo ALL DONE
