"""Is the recording one 440 Hz tone without a hole, at the level it was sent, left and right? 48 kHz, 16 bit, stereo. SPDX-License-Identifier: MIT"""
import math, struct, sys

b = open(sys.argv[1], "rb").read()[44:]
both = struct.unpack("<%dh" % (len(b) // 4 * 2), b[: len(b) // 4 * 4])
s = both[::2]
on = [i for i, v in enumerate(s) if v]
assert on, "nothing was heard"
assert s == both[1::2], "left and right differ"
assert max(s) > 480, "turned down: %d, should be 493" % max(s)   # usbplay sends 524, QEMU plays 0 dB at 240/255
tone = s[on[0] : on[-1]]
assert len(tone) > 9 * 48000, "only %.1f s of tone" % (len(tone) / 48000)
k = 2 * math.cos(2 * math.pi * 440 / 48000)   # in a pure tone each sample follows from the two before it
off = max(abs(tone[i + 1] - k * tone[i] + tone[i - 1]) for i in range(1, len(tone) - 1))
assert off < 4, "a hole or a wrong sample: off by %.0f" % off
print("the tone: %.1f s, no hole" % (len(tone) / 48000))
