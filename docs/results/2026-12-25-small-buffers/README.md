# Buffers under 5 ms, 25 December 2026

Real Pi 4 with βETA OS 1.2.1, Schiit Eitr 2, over a wired home network (Mac, 2.5 Gbit/s USB adapter, switch or router, Pi), a Mac (M1) with ETA 1.1.13, 0.5 ms sends, 1 minute per run, music at -138 dB. "Restarts" are streams that had to begin again. The DAC never ran dry in any run.

| Buffer | Rate | 1.1.13, Mac busy with builds | 1.1.13, Mac mostly quiet | With the fix |
|---|---|---|---|---|
| 4 ms | 44.1 kHz | clean | 1 gap | **clean** |
| 4 ms | 192 kHz | 4 gaps | 8,501 gaps, 1 restart | **clean** |
| 3 ms | 44.1 kHz | 2 gaps | 1 gap | 1 gap |
| 3 ms | 192 kHz | 20,453 gaps, 1 restart | 12,423 gaps, 1 restart | 3 gaps |
| 2 ms | 44.1 kHz | 9 gaps | 4,507 gaps | 4 gaps |
| 2 ms | 192 kHz | 25,164 gaps | 21,508 gaps, 1 restart | **clean** |
| 1 ms | 44.1 kHz | 47,344 gaps, 7 restarts | not run | not run |
| 1 ms | 192 kHz | 81,428 gaps, 3 restarts | not run | not run |

## The cause

Every 2 s the Mac looked up its network adapters' names, 27 to 35 ms on the queue that also receives the Pi's STATUS. The STATUS that waited made the level look too high, so the Mac slowed the music down. In a recording at 2 ms and 192 kHz the Pi's queue drained from 1.8 to 0.4 ms in 20 s. The fix is [eta-sender pull request 36](https://github.com/etaaudio/eta-sender/pull/36).

With it there were no false readings, no restarts, and never more than 4 gaps in a minute.

## Still open

- 2 and 3 ms are not free of gaps. The gaps left are packets that came about 2 to 3 ms late. Where they are held up isn't known yet. The Pi's receiver isn't likely: it plays from the same loop, and the DAC never ran dry.
- No packet was lost in 31 s at 20 ms with a send every 0.125 ms, about 248,000 packets. The test ended there because the Mac's network adapter was gone.
- At the start of a song the level begins about 0.5 ms too high, the correction overshoots, and after 10 to 15 s the level is up to 0.4 ms too low.
- One minute per run is short, and 4 ms was also clean in some runs without the fix.

## Our mistakes

- We blamed the slow correction first. A faster one would have made it worse.
- We then ruled out wrong readings after simulating a single one. One every 2 s does drain the buffer.
- The first runs shared the Mac with build tests.
- This page first said "direct cable". The Mac's adapter ran at 2.5 Gbit/s, which the Pi can't, so there is a switch or router in between.
