# What a new user may do to the card we publish, in an emulated Arm computer: start it without a DAC, pull the DAC and the cable, cut the power.
#   card-test.py <card.img, a copy: it gets written to> dac|cuts [seed]     SPDX-License-Identifier: MIT
import os, random, re, shutil, socket, subprocess, sys, time

card, what = sys.argv[1], sys.argv[2]
MON = "card.mon"
bad = []

class Computer:
    def __init__(self, dac=True):
        for f in ("console.txt", MON):
            if os.path.exists(f): os.remove(f)
        shutil.copy(card, "boot.img")   # the start-up program reads this copy, as it is now; our kernel writes to the card itself
        a = ["qemu-system-aarch64", "-M", "virt,acpi=off", "-cpu", "cortex-a72", "-smp", "4", "-m", "1024", "-display", "none",
             "-bios", "/usr/share/qemu-efi-aarch64/QEMU_EFI.fd", "-monitor", f"unix:{MON},server=on,wait=off", "-serial", "file:console.txt",
             "-drive", "if=virtio,file=boot.img,format=raw", "-drive", f"id=sd,if=none,format=raw,cache=writethrough,file={card}",
             "-device", "sdhci-pci", "-device", "sd-card,drive=sd", "-netdev", "user,id=l", "-device", "virtio-net-pci,netdev=l,id=net,romfile=",
             "-audiodev", "none,id=a", "-device", "qemu-xhci"] + (["-device", "usb-audio,audiodev=a,id=dac"] if dac else [])
        self.p = subprocess.Popen(a)
    def text(self):
        return open("console.txt", errors="replace").read().replace("\r", "") if os.path.exists("console.txt") else ""
    def count(self, what): return len(re.findall(what, self.text()))
    def wait(self, what, seconds, times=1):
        start = time.time()
        while time.time() - start < seconds and self.p.poll() is None:
            if self.count(what) >= times: return time.time() - start
            time.sleep(.2)
        return None
    def do(self, command):
        s = socket.socket(socket.AF_UNIX); s.connect(MON); s.sendall(command.encode() + b"\n"); time.sleep(.5); s.close()
    def cut(self): self.p.kill(); self.p.wait()

def check(ok, text):
    print("ok    " if ok else "FAILED", text, flush=True)
    if not ok: bad.append(text)

FAULT = "receiver stopped|receiver hangs|starting again|panic|mountroot>|FAIL"
if what == "dac":
    c = Computer(dac=False)
    t = c.wait("network open", 200)
    check(t is not None, f"starts without a DAC ({t and round(t)} s here)")
    time.sleep(40)
    check(c.count("BETA OS, music card") == 1 and not c.count(FAULT), "40 s without a DAC: no restart, no complaint")
    for i, out in enumerate((3, 20, 0), 1):
        c.do("device_add usb-audio,audiodev=a,id=dac")
        t = c.wait("DAC good", 40, i)
        check(t is not None, f"DAC plugged in, time {i}: plays after {t and round(t, 1)} s")
        if out: time.sleep(3); c.do("device_del dac"); time.sleep(out)
    c.do("set_link net off"); time.sleep(5); c.do("set_link net on"); time.sleep(5)
    check(c.p.poll() is None and not c.count(FAULT), "the cable out for 5 s: no restart, no complaint")
    c.cut()
else:
    random.seed(int(sys.argv[3]))
    for i in range(1, 5):   # the last start has no cut before it is judged
        c = Computer()
        t = c.wait("DAC good", 200)
        check(t is not None and not c.count(FAULT), f"start {i} after {i - 1} power cuts: DAC plays ({t and round(t)} s here)")
        time.sleep(random.choice((0, .2, .5, 1, 2, 4, 21)))   # the card is written to in the first seconds, and at 20 s
        c.cut()
print("--- the end of the console\n" + "\n".join(c.text().splitlines()[-30:]))
sys.exit(bool(bad))
