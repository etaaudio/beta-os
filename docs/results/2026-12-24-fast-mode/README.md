# Fast mode: buffers under 10 ms

Lyte OS's rules (`rx_fast`) switched on: a sender may ask for 0.5 ms and up, and send every 0.125 ms. Under 10 ms USB runs with blocks of 0.125 ms, or
the smallest the DAC has. Running dry no longer counts as a broken DAC. 20 ms stays the default. **Not on the real Pi yet.**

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
