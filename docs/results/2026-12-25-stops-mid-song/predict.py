# Predict each stop: a stream reopened mid-song sees a huge level, so the offset falls 20 ppm/s to -500 and is kept for the next stream.
import re
from datetime import datetime
T=lambda s: datetime.strptime(s,'%Y-%m-%d %H:%M:%S.%f').timestamp()
RIGHT=40.5; ppm=RIGHT; buf=None; start=None; first=True; chg=0; out=[]
def need(ppm,buf,limit):          # seconds until the drift has used up the buffer (+0.05 s of LOST_MS), or None
    t=lost=0
    while t<limit:
        t+=.001; ppm=max(-500,ppm-.02); lost+=(RIGHT-ppm)*1e-9
        if lost*1000>=buf: return t+.05,ppm
    return None,ppm
for l in open('/Library/Logs/ETA/etad.log',errors='replace'):
    m=re.match(r'(2026-12-25 07:\S+) etad: (.*)',l)
    if not m: continue
    t,x=T(m[1]),m[2]
    if re.match(r'play \d',x): first=True                # a song's start: no jump
    m2=re.search(r'streaming gen.* at (\d+) Hz',x)
    if m2: start,song,first=t,first,False; rate=m2[1]
    b=re.search(r'receiver buffer ([\d.]+) ms',x)
    end='IDLE but' in x or 'STREAMING -> CLOSING' in x
    if end and start:
        d=t-start; own='IDLE' in x and t-chg>.3
        if rate=='192000':
            p0=ppm
            if song: pred=None; ppm=RIGHT
            else: ppm=max(-500,ppm-20*d)
            nxt=None if song else need(p0,cur,200)[0]
            if d>1: print(f'{m[1][11:]} {cur:5} ms  ran {d:5.1f} s  {"STOPPED " if own else "closed  "} predicted stop: {"none (song start)" if song else "%.1f s"%nxt}   offset at start {p0:.0f}')
        start=None
    if b: cur=float(b[1]); chg=t
    if 'send cycle' in x or 'USB blocks of' in x: chg=t
