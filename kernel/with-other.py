#!/usr/bin/env python3
"""Our kernel and ODE in one, for an update that puts ODE behind βETA OS on its card:   with-other.py <kernel.elf> <ODE card.img> <new file>
kernel/other.h says what is in it, and reads it. ODE's start files become part 3, its other two lie inside part 4. Then eta-mkupdate signs it.
SPDX-License-Identifier: MIT"""
import hashlib, struct, sys
S, MB = 512, 2048
PLAN, START, FRONT, ZEROS = 98 * MB, 100 * MB, 4096, 1 << 31
PIECE = 64 * 1024 // S                 # a run has the size of what is written at once, or several
kernel, ode = open(sys.argv[1], "rb").read(), open(sys.argv[2], "rb")

ode.seek(446); t = ode.read(64)
(a, an), (b, bn), (c, cn) = [struct.unpack("<II", t[i + 8:i + 16]) for i in (0, 16, 32)]
assert t[4] == 0x0C and an and bn and cn and not any(t[48:]), "not a card with ODE's three parts"
def entry(kind, at, n): return struct.pack("<B3sB3sII", 0, b"\xfe\xff\xff", kind, b"\xfe\xff\xff", at, n)
def table(*e): return bytes(446) + b"".join(e).ljust(64, b"\0") + b"\x55\xaa"
box = START + an                       # part 4: a chain of two, each with a table of its own, 1 MB before it
p5, link = box + MB, box + MB + bn
p6 = link + MB

runs, data = [], []
def add(at, b):
    n = len(b) // S; zeros = 0 if any(b) else ZEROS
    if not zeros: data.append(b)
    if runs and runs[-1][0] + runs[-1][1] == at and runs[-1][2] == zeros: runs[-1][1] += n
    else: runs.append([at, n, zeros])
def part(at, n, to):
    ode.seek(at * S)
    for i in range(0, n, PIECE):
        x = bytearray(ode.read(min(PIECE, n - i) * S)); assert len(x) == min(PIECE, n - i) * S
        if to == START and i == 0:     # FAT32 notes where on the card it starts, twice
            for boot in (0, 6):
                if x[boot * S + 510:boot * S + 512] == b"\x55\xaa" and (boot == 0 or x[boot * S + 82:boot * S + 87] == b"FAT32"): x[boot * S + 28:boot * S + 32] = struct.pack("<I", START)
        add(to + i, bytes(x))
part(a, an, START)
add(box, table(entry(0x83, MB, bn), entry(0x05, link - box, MB + cn)))
part(b, bn, p5)
add(link, table(entry(0x83, MB, cn)))
part(c, cn, p6)

most = (FRONT - 88) // 8
assert len(runs) <= most, f"{len(runs)} runs, only {most} fit"
front = (b"ETA-WITH-OTHER-1" + struct.pack("<I", len(kernel)) + hashlib.sha256(kernel).digest() + struct.pack("<I", len(runs))
         + entry(0x0C, START, an) + entry(0x0F, box, 0) + b"".join(struct.pack("<II", at, n | z) for at, n, z in runs)).ljust(FRONT, b"\0")
with open(sys.argv[3], "wb") as f:
    f.write(front); f.write(kernel.ljust(-(-len(kernel) // S) * S, b"\0"))
    for d in data: f.write(d)
    size = f.tell()
assert size <= 200 << 20, "too large for βETA OS"
print(f"{size >> 20} MB, {len(runs)} runs; part 3 at {START}, part 4 at {box}, inside it {p5} and {p6}, all of it {(p6 + cn) // MB} MB")
