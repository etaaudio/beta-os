# The music card: first try

Under 5 minutes. You need a Raspberry Pi 4, your USB DAC, a network cable, a computer with ETA, and a **spare** SD card.
Everything on that card is erased. Don't use your ODE card.

1. Write `beta-os-music1.img.xz` to the spare card with Raspberry Pi Imager ("Use custom"). Choose "No" if it offers to change settings.
2. Turn the volume **all the way down**.
3. Put the card in the Pi. Connect the DAC to a blue USB socket, and the network cable straight to your computer. Then the power.
4. Wait about a minute. "Beta-OS" shows up in ETA by itself.
5. Play music, and turn the volume up slowly.

**Nothing there after two minutes?** Take the power off, wait a few seconds, and switch it on once more. The card then starts standard FreeBSD, which
plays as well. That start takes longer: give it two minutes.

**What to send back:** switch the Pi off, put the card in your computer, open the small drive that shows up, and send `RESULTS.TXT`. Also tell us
whether you heard music, and whether it broke up.

The settings are in `BETA.TXT` on the same drive: the name, the buffer, and three switches to find a fault.

**Not in this first card:** native DSD, buffers under 10 ms, other sources than ETA, Wi-Fi, HATs such as the Pi2AES, and the green light. It hasn't been on a real Pi
before: only in an emulator, which has neither the Pi's network port nor a real DAC.
