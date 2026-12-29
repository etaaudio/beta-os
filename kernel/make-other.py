#!/usr/bin/env python3
"""Puts ODE behind βETA OS on a card, for a test: make-other.py <βETA OS card.img, gets longer> <ODE card.img>
ODE's three parts: its start files as part 3, the other two inside part 4. The card's table doesn't have them yet: kernel/other.h adds them.
SPDX-License-Identifier: MIT"""
import struct, sys
S, MB = 512, 2048
PLAN, START = 98 * MB, 100 * MB
card, ode = open(sys.argv[1], "r+b"), open(sys.argv[2], "rb")

def parts(f):
    f.seek(446); b = f.read(64)
    return [struct.unpack("<4xB3xII", bytes([0, 0, 0, 0]) + b[i + 4:i + 16]) for i in range(0, 64, 16)]
def entry(kind, at, n): return struct.pack("<B3sB3sII", 0, b"\xfe\xff\xff", kind, b"\xfe\xff\xff", at, n) if kind else bytes(16)
def put(at, b): card.seek(at * S); card.write(b)
def copy(at, n, to):
    ode.seek(at * S); card.seek(to * S)
    while n:
        b = ode.read(min(n, MB) * S); n -= len(b) // S
        card.seek(len(b), 1) if not any(b) else card.write(b)   # the empty rest stays a hole

mine = parts(card)
assert not any(mine[2]) and not any(mine[3]) and mine[1][1] + mine[1][2] <= PLAN, "not a card with βETA OS alone"
(_, a, an), (_, b, bn), (_, c, cn), _ = parts(ode)
card.seek(0, 2); assert card.tell() <= PLAN * S
box = START + an                       # part 4: a chain of two, each with a table of its own, 1 MB before it
p5, link = box + MB, box + MB + bn
p6 = link + MB
card.truncate((p6 + cn) * S)
copy(a, an, START); copy(b, bn, p5); copy(c, cn, p6)
for boot in (0, 6):                    # FAT32 notes where on the card it starts, twice
    card.seek((START + boot) * S + 510)
    if card.read(2) == b"\x55\xaa": put(START + boot, b""); card.seek((START + boot) * S + 28); card.write(struct.pack("<I", START))
def table(*e): return bytes(446) + b"".join(e).ljust(64, b"\0") + b"\x55\xaa"
put(box, table(entry(0x83, MB, bn), entry(0x05, link - box, MB + cn)))
put(link, table(entry(0x83, MB, cn)))
put(PLAN, (b"ETA-OTHER-SYSTEM" + entry(0x0C, START, an) + entry(0x0F, box, 0)).ljust(S, b"\0"))
print(f"part 3 at {START}, part 4 at {box}, inside it {p5} and {p6}, all of it {(p6 + cn) // MB} MB")
