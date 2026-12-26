# The music card

For [the newest version](https://github.com/etaaudio/beta-os/releases/latest). You need a Raspberry Pi 4, your USB DAC, a network cable, a computer with
ETA, and a **spare** SD card. Everything on that card is erased. Don't use your ODE or Lyte OS card.

1. Download the file that ends in `card.img.xz`. No need to unpack it. Write it to the spare card with Raspberry Pi Imager ("Use custom"). Choose "No" if it offers to change settings.
2. Turn the volume **down**.
3. Put the card in the Pi. Connect the DAC to a blue USB socket, and the network cable straight to your computer. Then the power.
4. "Beta-OS" shows up in ETA by itself.
5. Play music, and turn the volume up slowly.

| Green light | Meaning |
|---|---|
| Steady | It works, and the DAC is taking sound |
| Fast blinking | Still starting, a check failed, or no working DAC |
| Off, or slow repeating flashes | It didn't start |

The red light goes off when the green one is steady, and comes back when it blinks. While it is off it can't warn you about a weak power supply.

**Settings**, in `BETA.TXT` on the small drive that shows up with the card in your computer:

| Line | What it does |
|---|---|
| `name=Beta-OS` | The name you see in ETA |
| `buffer_ms=20` | The buffer at the start. ETA can change it while it plays, from 0.5 ms; that lasts until the Pi restarts. **5 ms is the smallest that proved clean** |

**If something is wrong:** switch the Pi off, put the card in your computer, open the small drive and send `RESULTS.TXT`.

**Good to know**
- **A new version:** press "Check for update" beside the receiver in ETA Player. The music stops for about a minute. If the new version fails, the Pi goes back by itself after
  about three minutes. Cards older than 1.2.0-beta.1 have to be written again once.
- You can switch the Pi off at any time, but best not during an update. If your computer then offers to check or repair the card, that is harmless and not needed.
- One sender plays at a time. If another one, BAE for example, is playing to the Pi, ETA has to wait.
- Use the cable. Over Wi-Fi there were gaps.
- Unplug the DAC and plug it in again: the music comes back by itself.

**Not in it yet:** native DSD, other sources than ETA and BAE, Wi-Fi on the Pi itself, and HATs such as the Pi2AES.
