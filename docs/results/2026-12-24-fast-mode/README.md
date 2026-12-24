# Fast mode: buffers under 10 ms

Lyte OS's rules (`rx_fast`) switched on: a sender may ask for 0.5 ms and up, and send every 0.125 ms. Under 10 ms USB runs with blocks of 0.125 ms, or
the smallest the DAC has. Running dry no longer counts as a broken DAC. 20 ms stays the default.

**On the real Pi** (card music8, Eitr 2, cable, silence at 192 kHz from the Mac's own player, 20 s counted per row, [raw](real-pi.txt)):

| Buffer | Sends | Gaps | Late packets | DAC ran dry | Interrupts a second | Sound core |
|---|---|---|---|---|---|---|
| 20 ms | 0.5 ms | 0 | 0 | 0 | 7 | 1 |
| 10 ms | 0.5 ms | 0 | 0 | 0 | 6 | 1 |
| 5 ms | 0.5 ms, twice | 0 and 0 | 0 | 0 | 9 and 6 | 1 |
| 5 ms | 0.25 ms | 0 | 0 | 0 | 6 | 1 |
| 4 ms | 0.5 ms | 0 | 0 | 0 | 7 | 1 |
| 3 ms | 0.5 ms | **2** | 0 | 0 | 9 | 1 |
| 2 ms | 0.5 ms | **35, and a new stream** | 28 | 0 | 7 | 1 |

- **5 ms is the smallest that was clean more than once;** 4 ms was clean in its only run.
- The DAC never ran dry, at 3 and 2 ms neither. So the Pi kept up with USB, and what was missing hadn't come in time. Whether the Mac or the way there
  held it up wasn't measured.
- Memory: 86.6 to 88.9 MB.
- A first try measured nothing: another sender (BAE) was playing to the Pi, which turned ETA away as it should. It is not in the file.
- **Music at 5 ms, 6.5 minutes:** 44.1 kHz, 16 bit, the Mac's own sound output, sends of 0.5 ms: 0 gaps, 0 late packets, never dry, 6 interrupts a second, 1 on
  the sound core, 88.9 MB. The user stopped the test there.
- **The level isn't steady in that music:** readings from 2.6 to 9.2 ms in the first two minutes, 5 to 8 after that, and the sender's correction went from -34 to
  -253 ppm. No gap came of it. Not looked into; it is the sender's side.
- Not shown: rare gaps over hours, music at other rates at these sizes, a Windows or Linux sender.

**Simulation of the rules** ([program](simulation.c), [output](simulation.txt)), pretend time, no FreeBSD, no USB. With blocks of 2 ms, 20 and 10 ms
behave the same with fast mode on and off. 5, 3, 2 and 1 ms: no gap when sends come on time or up to a quarter of the buffer late.

**GitHub's emulator** ([lines](github.txt), run 51625717901). QEMU's DAC takes a packet a millisecond, so blocks are 1 ms. GitHub's computers stand still
for longer than these buffers, so gaps are told there, not judged.

| Buffer | MUSIC | MUSICCHECK |
|---|---|---|
| 20 ms, a minute | whole | whole |
| 5 ms, 11 s | whole | 2 gaps, 2 late packets |
| 3 ms, 11 s | 1 jump, and a new stream by itself after 5 s | 5 gaps, 10 late packets, ran dry once |
| back to 20 ms | whole | whole |

- **The new stream at 3 ms** (twice, only in MUSIC): the sender says the receiver was idle. The likely cause is the rule that ends a stream whose
  packets all come too late; a DAC in QEMU that catches up after a stop would do that. Not shown.
- Interrupts with fast mode on, without USB: about 8 to 14 with ODE's layout, sound core 0.9 to 1.0. As before.
