# Pulls and plugs the emulator's DAC when the card's test asks for it: plug.py <console file> <monitor socket>.   SPDX-License-Identifier: MIT
import re, socket, sys, time
s = socket.socket(socket.AF_UNIX); s.connect(sys.argv[2])
seen = 0
while True:
    asked = re.findall(r"NOW: pull the DAC's plug for (\d+)", open(sys.argv[1], errors="replace").read())
    if len(asked) > seen:
        n = int(asked[seen]); seen += 1
        time.sleep(8); s.sendall(b"device_del dac\n"); time.sleep(n); s.sendall(b"device_add usb-audio,audiodev=a,id=dac\n")
        print("plug pulled for", n, "s", flush=True)
        if seen == 2: break
    time.sleep(.3)
