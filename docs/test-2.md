# Test 2: our small kernel on a real Pi 4

**Set aside on 2026-12-23:** the owner wants a card with music first ([plan](designs/first-music-card.md)). It stays as our own check. That card plays by now: [how to use it](music-card.md).

About 7 minutes. It plays a **test tone, not ETA music**: βETA OS has no receiver yet. You need a Raspberry Pi 4, your USB DAC and a
**spare** SD card. Everything on that card is erased.

1. Write `beta-os-test2.img.xz` to the spare card with Raspberry Pi Imager ("Use custom"). Choose "No" if it offers to change settings.
2. Turn the volume **down**. Connect only the DAC and the power. No network cable.
3. After about a minute there is a **low tone** for 10 seconds. Then about 2 minutes of silence while it counts.
4. A **high tone** starts. Pull the DAC's USB plug from the Pi, count to **3**, and put it back. A low tone plays for 10 seconds.
5. The **high tone** comes again. Pull the plug, count to **30**, and put it back. A low tone plays for 10 seconds.
6. Wait 20 seconds more, unplug the Pi, put the card in your computer and open `RESULTS.TXT`.

**If it stays silent** for more than 3 minutes, or a tone doesn't come back: unplug the Pi's power, plug it in again and wait 3 minutes. The card
then starts standard FreeBSD, which adds its own short test to `RESULTS.TXT`. That answer is as useful as a good one.

## What it looks at

| Question | In `RESULTS.TXT` |
|---|---|
| Does our 7 MB kernel start on a Pi and play? | `OK` under "as FreeBSD does it, with a tone" |
| What do our two changes save? | `interrupts a second` under each `==` line, by source |
| Does it survive a DAC that goes away? | `SOUND IS BACK` twice, and no `STUCK` |
| Does unplugging lose memory? | the `memory` lines before and after |

All with a cushion of 20 ms. `NOT CLEAN` played with holes; `FAIL` says what stopped it.
