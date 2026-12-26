#!/usr/bin/env python3
"""Step 0 of docs/designs/songs_ahead.md: does the network carry a whole song of 192 kHz at once? burst.py <interface> <speeds> [seconds, 60]
Plays silence (44.1 kHz) to an ETA receiver and sends the song (4 minutes, or what fits the time) beside it under another generation: the receiver drops those, but counts them.
Speed 1 sends evenly, as today. Stops when the user plays something. SPDX-License-Identifier: MIT"""
import json, math, os, socket, struct, sys, time
IF, SPEEDS, SECS = sys.argv[1], [float(x) for x in sys.argv[2].split(",")], int(sys.argv[3]) if len(sys.argv) > 3 else 60
T = dict(AUDIO=1, HELLO=16, CAPS=17, OPEN=18, OPEN_OK=19, CLOSE=20, STATUS=32, ERROR=127)
RATE, BPF, CYCLE, SONG = 44100, 8, 4000, 240
idx = socket.if_nametoindex(IF)
s = socket.socket(socket.AF_INET6, socket.SOCK_DGRAM); s.setsockopt(41, 125, idx); s.setsockopt(41, 62, 1); s.setblocking(False)   # IPV6_BOUND_IF, IPV6_DONTFRAG
s.setsockopt(41, socket.IPV6_MULTICAST_HOPS, 1); s.setsockopt(41, socket.IPV6_MULTICAST_IF, idx); s.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 1 << 20)
epoch = struct.unpack("<H", os.urandom(2))[0]
def tlv(t, v): return bytes([t, len(v)]) + v
def msg(kind, *f): b = b"".join(f); return struct.pack("<2sBBHH", b"WF", 1, T[kind], epoch, len(b)) + b
def read():
    out = []
    while True:
        try: b, a = s.recvfrom(4096)
        except OSError: return out
        if b[:2] != b"WF" or len(b) < 8: continue
        f, i = {}, 8
        while i + 2 <= len(b): f[b[i]] = f.get(b[i], b"") + b[i + 2:i + 2 + b[i + 1]]; i += 2 + b[i + 1]
        out.append((b[3], f, a))
def theirs(ours):   # the user's music, through ETA's own service; ours: our stream is on, so the state says nothing
    if IF == "lo0": return False
    c = socket.socket(socket.AF_UNIX); c.settimeout(1); b = b""
    try:
        c.connect("/var/run/eta/etad.sock"); c.sendall(b"status\n")
        while True:
            b += c.recv(65536)
            try: st = json.loads(b); return st["io_running"] or st["playing"] or (st["state"] == "STREAMING" and not ours)
            except ValueError: pass
    except OSError: return False
    finally: c.close()
def wait(kind, sec):
    end = time.time() + sec
    while time.time() < end:
        for k, f, a in read():
            if k == T[kind]: return f, a
            if k == T["ERROR"]: sys.exit("receiver: " + f.get(0x21, b"?").decode())
        time.sleep(.005)
if theirs(False): sys.exit("the user is playing: not started")
me = tlv(1, b"\1") + tlv(2, b"ETA burst test") + tlv(0x19, b"eta-burst-test-0")
pi = None
for _ in range(8):
    s.sendto(msg("HELLO", me), ("ff02::1", 47111, 0, idx)); r = wait("CAPS", 1)
    if r: caps, pi = r; break
if not pi: sys.exit("no receiver answers on " + IF)
size = min(struct.unpack("<H", caps[5])[0], 1452); per = (size - 24) // BPF
print("receiver", caps[2].decode(), "| packets of", size, "| buffer", struct.unpack("<H", caps[0x1a])[0], "ms", flush=True)
gen = struct.unpack("<H", os.urandom(2))[0]
def run(speed):
    global gen
    gen = (gen + 1) & 0xffff; other = (gen + 9) & 0xffff; o = struct.pack
    ppc = math.ceil((math.ceil(RATE * CYCLE / 1e6 * 1.0005) + 1) * BPF / (size - 24))
    open_ = msg("OPEN", tlv(7, o("<H", gen)), tlv(8, b"\4"), tlv(9, o("<I", RATE)), tlv(5, o("<H", size)), tlv(10, bytes([ppc])), tlv(11, o("<H", CYCLE)))
    close = msg("CLOSE", tlv(7, o("<H", gen)))
    for _ in range(5):
        s.sendto(open_, pi)
        if wait("OPEN_OK", .5): break
    else: sys.exit("the stream did not open")
    zero = bytes(size - 24); pos = seq = sent = full = 0; t0 = t = last = asked = time.monotonic(); song = 192000 * SONG // per
    level, beats, c1, worst, ended, had, stalls, late = [], [], None, 0., 0., 0, [], 0.
    while (e := time.monotonic() - t0) < SECS + 1.5 and not ended:
        due = int(e * RATE) - pos
        for k in range(max(ppc, min(math.ceil(due / per), 40))):   # a send of the silence that plays; more after a stall of the Mac
            n = min(max(due, 0), per); due -= n
            try: s.sendto(o("<2sBBHHIIQ", b"WF", 1, 1, gen, n, seq, k == 0, pos) + zero[:n * BPF], pi)
            except OSError: full += 1
            seq += 1; pos += n
        if e < SECS:   # the song at this speed, without a break, then rest
            upto = int(min(e * speed / SONG, 1) * song)
            for _ in range(min(upto - sent, 2 * math.ceil(speed * 192000 * CYCLE / 1e6 / per))):   # catches up at twice the speed at most
                try: s.sendto(o("<2sBBHHIIQ", b"WF", 1, 1, other, per, sent, 0, 0) + zero[:per * BPF], pi)
                except OSError: full += 1; break   # the Mac's own queue is full: later
                sent += 1
        for k, f, a in read():
            if k == T["ERROR"]: sys.exit("receiver: " + f.get(0x21, b"?").decode())
            if k == T["STATUS"] and f.get(6) != b"\2" and .5 < e < SECS and not ended: ended = e; break
            if k != T["STATUS"] or f.get(7) != o("<H", gen) or 0x13 not in f: continue
            c1 = struct.unpack("<6I", f[0x13]); had = sent; at = time.monotonic(); at - last > .25 and stalls.append(f"{e:.1f}s:{(at - last) * 1000:.0f}ms/Mac {late * 1000:.0f}ms"); beats.append(at - last); last = at
            if e > 2: level.append(struct.unpack("<I", f[0x12])[0] / RATE * 1000)
        if time.monotonic() - asked > 1:
            asked = time.monotonic()
            if theirs(True): s.sendto(close, pi); sys.exit("the user plays something: stopped")
        t += CYCLE / 1e6; late = time.monotonic() - t; worst = max(worst, late)
        if late > .1: t = time.monotonic()
        elif late < 0: time.sleep(-late)
    for _ in range(3): s.sendto(close, pi); time.sleep(.2)
    if not c1 or not level: sys.exit("no reports from the receiver")
    lost = (had if ended else sent) - c1[5]   # had: on its way still counts as lost
    if ended: print(f"  ended by the receiver after {ended:.1f} s; last report {(time.monotonic() - last) * 1000:.0f} ms before", end=" | ")
    print(f"speed {speed:g}: {speed * 12.3:.0f} Mbit/s, sent {sent}, lost {lost} ({100 * lost / max(sent, 1):.2f} %) | silence: gaps {c1[0]} late {c1[1]} dry {c1[3]}"
          f" | level {min(level):.0f}..{max(level):.0f} ms | longest without a report {max(beats) * 1000:.0f} ms | Mac: queue full {full}, latest {worst * 1000:.0f} ms | pauses over 250 ms {stalls} | load {os.getloadavg()[0]:.0f}", flush=True)
for v in SPEEDS: run(v); time.sleep(2)
print("BURSTS DONE")
