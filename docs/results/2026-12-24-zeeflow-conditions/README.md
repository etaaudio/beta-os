# Interrupts under ZeeFlow's conditions, as near as our DAC allows

ZeeFlow's figures are its authors' own ([page](https://github.com/Comzee/ZeeFlow/blob/main/docs/kernel/isolation-and-interrupts.md), read 2026-12-24):
Raspberry Pi 4 or Compute Module 4, Linux, 2 cores running, 705.6 kHz to USB. We have not run ZeeFlow.
Ours: real Pi 4, card music8, 4 cores running, Eitr 2, silence, buffer 300 ms. Both count every interrupt of every core that runs, clock and signals between cores too,
over 10 s. [Readings](readings.txt).

| | Packets a second | All | Sound core | Gaps |
|---|---|---|---|---|
| **ZeeFlow**, 705.6 kHz | about 5,100 | 226.3 | 47.5 | none, they say |
| **βETA**, 192 kHz, sends of 4 ms | 1,200 | 6-7 | 1 | 0 |
| **βETA**, 192 kHz, sends of 0.125 ms | 7,681 | 5-7 | 1 | 0 |
| **βETA**, 44.1 kHz, sends of 4 ms | 240 | 6-7 | 1 | 0 |

- **Neither the sample rate nor the number of packets changes βETA's count:** 4.4 times the samples, and 32 times the packets, gave the same. So 705.6 kHz should too, but it is not shown.
- **Left out:** the first 10 s count of the two runs with 4 ms sends, 48 and 50. It spans the start of the stream or the change of settings.
- **Not equal:** the sample rate (we haven't played above 192 kHz to this DAC); ZeeFlow's bursts every 100 ms (ETA sends every 4 ms at most); 4 cores against 2; and above all the way of working: βETA's sound core
  never rests and looks for itself, ZeeFlow's sleeps between pieces. Interrupts don't show what that costs in heat and power. Not measured.
