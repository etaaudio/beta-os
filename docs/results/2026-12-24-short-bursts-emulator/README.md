# Short bursts through the whole emulator

**The question:** on the real Pi a listener missed some notes of 0.5 to 0.6 s when the sender closed and opened the stream between them. Are they lost inside βETA OS?

**In the emulator: no.** 80 of 80 bursts reached the emulated DAC whole: from their first frame, 28,800 of 28,800 frames, none wrong, silent or skipped. The DAC was not started
once during these steps.

ETA's real Linux sender (`38e828a`), our kernel and receiver, FreeBSD's USB, QEMU's DAC at 48 kHz/16 bit, buffer 20 ms, sends every 0.5 ms. The DAC's recording is compared with what was sent.

| Step in `kernel/music-test.sh` | Pauses | MUSIC | MUSICCHECK |
|---|---|---|---|
| `bursts`: one sender process, its player gets the file again each time, so the stream opens, ends and closes | 10 of about 0.1 s, 10 of about 1 s | 20 of 20 | 20 of 20 |
| `senders`: a new sender process (`--seconds 0.6`) each time | 4 of about 0.1 s, 5 of about 1.1 s | 10 of 10, in both runs | 10 of 10, in both runs |

The shortest pause was 80 ms. No burst step that sent anything needed its second try.

**The receiver's own list agrees.** Built with `-DSOUNDS` (`rx/sounds.h`, this branch only) it wrote one line of 600 ms for each of the 80. Its pauses are those of the recording,
within the 10 ms steps of our log.

Runs: [1](https://github.com/etaaudio/beta-os/actions/runs/51688345538), [2](https://github.com/etaaudio/beta-os/actions/runs/51690685411).

## What failed

- **Run 1, `bursts`: nothing was sent at all, in all four tries. Our test's mistake, and a fault in the sender.** Started with `--player` alone, eta-send begins at 44.1 kHz/16 bit. If the
  DAC doesn't list that, it never looks at its files and stays silent, without a word (`linux/eta-send/main.c` 1529 and 1677). Run 2 gives it 48 kHz at the start.
- **Run 2, MUSICCHECK: "USB blocks of 1 ms" was clean only at its second try.** That is another step, before the bursts. Not looked into.

## Read in the code

- Nothing mutes or waits after an OPEN, but for silence up to the buffer level. In the same format the DAC isn't touched (`rx/main.c`, `rx_output`).
- After CLOSE, what has arrived plays out. An OPEN drops what is not yet in the DAC's queue (`lyte-os/rx/eta.c` 328 to 330). With the pretend DAC of the
  [first test](https://github.com/etaaudio/beta-os/tree/try-once/docs/results/2026-12-24-short-bursts), 192 kHz/24 bit, 5 bursts each: an OPEN right after CLOSE cost the last 1.9 to 2.3 ms
  of 5 of 5; with 2, 5, 10, 15, 20, 25, 30 and 50 ms between them all were whole. Far too little to lose a note.
- **"0 gaps" proves less than it seems.** The counters are sent only while the stream is open (`eta.c` 164) and are cleared by the next OPEN (329). Packets missing at the very end are not
  counted at all: after CLOSE the stream ends at the newest one that came (269 and 270). So a gap in the last moments of a short burst may never be shown.

## Not shown by this

- 192 kHz/24 bit, a high speed DAC with feedback, the real Pi's USB and network chips: the emulated DAC has 48 kHz/16 bit only.
- What the USB to S/PDIF converter, or the DAC behind it, does with short sounds after silence.
- The Mac's sender. Measured there by another test: CLOSE about 8 ms after a pause, OPEN 1 to 3 ms after the resume, first sound within about 20 ms, a 5 ms fade and then 1 to 200 frames of
  zeros. Its 1.1.4 leaves out the first 3 to 17 ms of a note after each start, a known fault of the sender. These bursts have no fade and no pause and resume.

**Next:** a card with `-DSOUNDS` on the real Pi. If it lists every note at full length, they are lost behind the receiver's hand-over to USB; if not, before it.
