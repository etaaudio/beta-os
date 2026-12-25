# Looking for stops in the music, and how fast it starts with 1.2.0

Real Pi 4 with βETA OS 1.2.0, Schiit Eitr 2, ETA 1.1.9 on a Mac, over the network cable, buffer 20 ms, sends of 0.5 ms. Nearly silent files, as ETA closes the stream in real silence.

## The stops: not seen again

At 18:51:05 and 18:51:59 that evening, the Mac heard nothing from the Pi for 500 ms, gave up, and streamed again 1.6 to 1.7 s later. The Pi hadn't restarted. ETA's log shows the same with older
versions: 134 of 2,033 streams before 1.2.0-beta.3, 5 of 13 with it, 2 of 9 with 1.2.0. Some of those are cables pulled on purpose and other tests, so the numbers can't be compared.

| 5 minutes each, 44.1 kHz | Mac's load, 1 minute, highest or last | Streams lost | Gaps | Longest answer to ping, 5 a second | Mac late by more than 100 ms |
|---|---|---|---|---|---|
| From ETA's own playback, ETA's complete test running | 24 | 0 | 0 | 36 ms | never |
| As a normal Mac app plays, the same test running | 9 | 0 | 0 | 3 ms | never |
| As a normal Mac app plays, no test running until the last 2 s | 10 | 0 | 0 | 40 ms | never |

**So:** load on the Mac alone doesn't cause it, as far as 15 minutes can show. **The cause is still open.** The first stop fell in a run of ETA's complete test, the second didn't.
The Mac's log has no times; with them, the next stop could be placed.

## The start after a change of rate: confirmed

From the close of the old stream to 20 ms of the new one waiting in the Pi, 5 changes: **44.1 to 192 kHz 0.25, 0.26 and 0.19 s; 192 to 44.1 kHz 0.21 and 0.21 s.** The stream was
never given up in between. Before: about 1.7 and 0.7 s, with βETA OS 1.2.0-beta.2 or older and an older ETA. The moment the DAC sounds wasn't measured.

`watch.py` is the program; `busy.txt`, `app.txt` and `quiet.txt` are its notes, `switch.txt` those of the changes.
