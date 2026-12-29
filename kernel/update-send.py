#!/usr/bin/env python3
"""Sends an update to a receiver, as ETA will:   update-send.py <address%adapter, or ff02::1%adapter> version | send <file.update> [cut | half] | keep <version> | switch
SPDX-License-Identifier: MIT"""
import os, socket, struct, sys, time
T_HELLO, T_CAPS, T_UPDATE, T_STATE = 0x10, 0x11, 0x19, 0x1A
STATES = ["", "receiving", "writing", "written", "kept", "refused"]
where, what, *more = sys.argv[1:]
s = socket.socket(socket.AF_INET6, socket.SOCK_DGRAM)
to = socket.getaddrinfo(where, 47111, socket.AF_INET6, socket.SOCK_DGRAM)[0][4]
s.bind(("::", 0))

def tlv(tag, v): return b"".join(bytes([tag, len(v[i:i + 255])]) + v[i:i + 255] for i in range(0, len(v), 255))
def message(kind, body): return b"\x57\x46\x01" + bytes([kind]) + struct.pack("<HH", 1, len(body)) + body
def fields(b):
    d, at = {}, 8
    while at + 2 <= len(b): d[b[at]] = b[at + 2:at + 2 + b[at + 1]]; at += 2 + b[at + 1]
    return d
def ask(kind, body, answer, tries=50):
    global to   # found by its answer
    s.setblocking(False)   # a late answer to the last question is not the answer to this one
    try:
        while s.recv(9000): pass
    except OSError: pass
    for _ in range(tries):
        try: s.sendto(message(kind, body), to)
        except OSError: time.sleep(.2); continue
        until = time.time() + .2
        while (left := until - time.time()) > 0:
            s.settimeout(left)
            try: b, at = s.recvfrom(9000)
            except OSError: break
            if len(b) >= 8 and b[3] == answer: to = at; return fields(b)
    sys.exit("no answer")
def caps(tries=50): return ask(T_HELLO, tlv(0x01, b"\x01") + tlv(0x02, b"test") + tlv(0x19, b"update-send-test"), T_CAPS, tries)
def step(n, body=b""):
    d = ask(T_UPDATE, tlv(0x28, bytes([n])) + body, T_STATE)
    return STATES[d[0x2C][0]], d[0x2C][1], struct.unpack("<I", d.get(0x2A, b"\0\0\0\0"))[0]
def wait(n, body, good):
    t = time.time()
    while time.time() - t < 120:
        r = step(n, body)
        if r[0] == good: print(f"{good} after {time.time() - t:.1f} s"); return
        if r[0] != "writing": sys.exit(f"{r[0]}, reason {r[1]}")
        time.sleep(.5)
    sys.exit("not in time")

c = caps(600)
print("it runs", c.get(0x27, b"none").decode(), flush=True)
print("no way back:", "yes" if c.get(0x32) == b"\1" else "not said", flush=True)
print("it can start:", c.get(0x33, b"nothing else").decode(), flush=True)
if what == "send":
    f = open(more[0], "rb").read(); head, data = f[:180], f[180:]
    state, why, at = step(1, tlv(0x29, head))
    if state != "receiving": sys.exit(f"{state}, reason {why}")
    t, n = time.time(), 0
    while at < len(data):
        if more[1:] == ["half"] and at > len(data) // 2: sys.exit("half of it sent")
        state, why, at = step(2, tlv(0x2A, struct.pack("<I", at)) + tlv(0x2B, data[at:at + 1275])); n += 1
        if state != "receiving": sys.exit(f"{state}, reason {why}")
    print(f"{len(data)} bytes in {n} pieces, {time.time() - t:.1f} s", flush=True)
    if more[1:] == ["cut"]: step(3, tlv(0x29, head))
    else: wait(3, tlv(0x29, head), "written")
elif what == "keep": wait(4, tlv(0x27, f"beta-os {more[0]}".encode()), "kept")
elif what == "switch": wait(5, tlv(0x33, b"ode-os"), "written")
