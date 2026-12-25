# Update the Pi from ETA Player

**Status:** built, in βETA OS 1.2.0 and ETA 1.1.7. This is the plan as it was approved. One thing changed since: ETA Player has a button that looks for a new version, only when pressed.

## The problem

A new βETA OS or Lyte OS means taking the SD card out, writing it on a computer and putting it back. Everything on the card is erased, settings too.

## What it does

You download the update file in your browser. In ETA Player you click **Update the Pi** and choose that file, or drop it on the window. ETA Player says **"Beta-OS 1.2.0 becomes
1.3.0"** and asks for a yes. Then the music stops, the new system goes to the Pi, and the Pi restarts. If the new system does not work, the Pi goes back to the old one.

**ETA Player never looks for updates by itself.** The owner decided that. It asks nothing of GitHub or anyone else.

**Goals**
- Choose a file and say yes, over the network or a single cable. Neither the Pi nor ETA Player needs the internet.
- A failed update, or the power going off during one, leaves a Pi that starts.
- Only systems made by ETA Audio are accepted.
- While music plays: no extra interrupts, and nothing more written to the card than now.
- βETA OS and Lyte OS work the same way.

**Not in the first version**
- Looking for updates, downloading them, or updating without a yes.
- ETA Player on Windows, and ODE.
- The Pi's own start-up files, and going back to an older version. Both need a new card, as now.

**Today's cards can't do this.** One more card has to be written by hand, the first with this feature. 1.1.0 is not changed.

## How it works

```
 file you chose --> ETA Player --> ETA on the Mac --network--> receiver on the Pi --> starter on the Pi --> SD card
                    asks, shows    sends the pieces            no rights: only       checks the
                    progress       and "keep"                  collects              signature, writes
```

1. **Which version runs.** The Pi adds its system and version to the message that already carries its name (CAPS), for example `beta-os 1.2.0`. An older card sends none: ETA Player
   then says that the card must be written once by hand.
2. **Is it newer.** ETA Player reads the version in the file's header and compares it with the Pi's. A file that is older, the same, or for another system is refused at once, in plain
   words. The Mac and the Pi compare with the same code; 1.3.0-beta.1 is older than 1.3.0. Pre-releases work the same way: whoever downloads one has chosen it.
3. **The update file.** Each release gets one more file, for example `beta-os-1.3.0.update`: a short header, then the system file. The header has the system's name, the board, the
   version, the length, the SHA-256 of the system file, and an Ed25519 signature over all of that.
4. **Sending.** The header goes first. The Pi refuses it at once if the signature is wrong, it is for another system or board, it isn't newer than the running version, or **the Pi is
   itself on trial**. Then one piece at a time, each answered with the next place wanted, so a lost packet is simply sent again. 9 MB is about 6,500 pieces.
   - One computer at a time. Until it is done the Pi refuses music and other updates. After 10 s without a piece it gives up.
   - "Begin" with the same header carries on where it was, also after the receiver restarted or the cable was out.
   - ETA on the Mac does not switch to another receiver meanwhile.
5. **Writing and checking.** The receiver has no rights and only fills memory it shares with the starter. The starter copies the header and checks its signature, writes the system file
   to the place that is not in use, then **works out the SHA-256 of what it reads back from the card**. Only if that is the one in the signed header does it go on. So nothing the
   receiver does to that memory can slip in another system. A second process does the writing, so that the starter keeps feeding the watchdog.
6. **Trying it once.** The starter sets a mark that counts for one start only, and restarts the Pi.
7. **Keeping it.** ETA on the Mac sees the Pi back with the new version, and the DAC back if there was one before. It then sends "keep", until the Pi answers. Only now does the Pi make
   the new system the usual one. After 3 minutes without "keep" the Pi restarts, into the old system.

### Trying once, on each system

| | βETA OS | Lyte OS |
|---|---|---|
| Two places on the card | `/boot/a/kernel`, `/boot/b/kernel` | `lyte-a.img`, `lyte-b.img` |
| Which one is usual | `kernel=` in `/boot/loader.conf.local` | `kernel=` in `config.txt` |
| Start the other one once | `nextboot.conf`, FreeBSD's own way, on a small second partition: the loader can't write to the first | the Pi's own `tryboot`, with a file `tryboot.txt` |
| Who clears the mark | the loader, before it loads the system | the Pi, before it loads the system |
| How the system knows it is on trial | a line in `nextboot.conf` | a word on the start line that only `tryboot.txt` gives |
| Can write to the card now | yes, it writes `RESULTS.TXT` | **no: its kernel has no SD card support** |

- **Both places are files of a fixed size, larger than needed, made with the card.** An update only overwrites what is inside them. The card's table of files is never changed, which the
  old system needs too.
- `nextboot.conf`, `tryboot.txt`, `loader.conf.local` and `config.txt` are changed the same way: in place, the same length, within one 512-byte sector. `nextboot.conf` and `tryboot.txt`
  get the right place, a or b, before each trial and are read back.

### When things go wrong

| What | What happens |
|---|---|
| Power off while sending or writing | The old system starts |
| Power off during the trial | The old system starts. The update must be started again |
| The new system stops early (panic) | The Pi restarts by itself, into the old one |
| The new system hangs before our starter runs its watchdog | **The Pi stands still until the power is taken off and on.** Then the old one starts |
| It runs, but has no network, or no longer finds the DAC | Back to the old one after 3 minutes |
| The Mac sleeps or is off during the trial | Back to the old one after 3 minutes |
| It passes the trial, but has a fault nobody noticed | It stays. A newer version mends it, or a card written by hand |
| Power off in the instant the usual system is switched | The Pi may start either one |
| The SD card itself spoils data when the power goes | No layout prevents that fully. The card must then be written by hand |

## Safety

The network can't be trusted: the Pi pairs with any computer that asks. So everything rests on the signature. Without the private key nobody can install their own system. What
somebody on the same network still can do: install any newer version we ever signed, also a pre-release or one we withdrew, or keep the Pi busy.

**Only a release the owner approved is signed,** in a step of its own, never by the tests that run on every change. Tests use another key, which no published card knows.

**The owner decides where the private key is kept:**

| | At GitHub, as a secret | On the owner's Mac |
|---|---|---|
| Work for each release | None beyond the yes to the release | One command on the Mac |
| Who could sign a bad system | Whoever takes over the GitHub account | Whoever takes over the Mac |
| Fails when | The account is taken over | The Mac is not at hand |

In both cases the card knows two public keys. The second private key is a spare, kept offline, so that losing the first does not make every card useless.

## Alternatives

- **ETA Player writes the SD card.** Simple, but the card still has to come out, and it needs administrator rights and a way to never pick the wrong disk.
- **ETA Player looks for new versions,** once a day or with a button. The owner doesn't want it to search.
- **The Pi downloads by itself.** Not with only a cable to the Mac. It would need internet, encryption and certificates in a system that has two programs.
- **Overwrite the running system, no second place.** Less work. A power cut or a bad version leaves a Pi that doesn't start.
- **Two whole partitions, as the Pi's documentation shows.** Also updates the start-up files, but βETA OS starts through U-Boot, which looks for its files by itself.
- **FreeBSD's `NextLoaderEnv` for βETA OS.** U-Boot keeps it only on a partition of another type, and our kernel can't set it. `nextboot.conf` needs neither.
- **A password in place of a signature.** It travels over a network anyone may listen to.

## To prove first, before the rest is built

Each can stop the plan. All on a spare card.

1. **βETA OS, one-time start on the real Pi.** `kernel/again.h` and the older, larger card already did this with `nextboot.conf`; our results don't show the way back tried on a real Pi. A good
   system, one that panics, one that hangs. After each trial the power is cut, to see that the mark is really gone. Also that the loader accepts a file longer than the system in it.
2. **Lyte OS, SD card support in its kernel,** with interrupts and memory measured before and after. If they rise while music plays, it is only switched on during an update.
3. **Lyte OS, `tryboot` on the real Pi.** Lyte's kernel must send that request itself. Early Pi 4 boards and old start-up chips may not know it: say which do.

If 1 fails, βETA OS waits and Lyte OS goes first; if 2 or 3 fails, the other way round.

**What the emulator can show:** sending, refusing, writing, and power cuts during those. It starts without U-Boot and without the Pi's start-up chip, so trying once is proven on the
real Pi only.

## What changes

**`eta-protocol`** (the ETA session)
- `docs/SPEC.md`, `common/eta_proto.h`, `common/eta_proto.c`: the next free revision. A field for system and version in CAPS; two messages, UPDATE (begin, piece, end, keep) and its
  answer (next place wanted, written, kept, refused and why). A field holds 255 bytes at most, so a piece is several fields of one kind, put together again, with its place in bytes.
- `docs/status-socket.md`: the new command and its progress.
- `common/eta_update.h`, `common/eta_update.c` (new): read, check and compare versions, for everybody. An existing small Ed25519 and SHA-256 program with a free licence.
- `tests/`, `.github/workflows/ci.yml`: wrong signature, wrong system, older version, shortened and damaged files.

**`eta-sender`** (the ETA session)
- `mac/Daemon/control.c`, `etad.h`, `status_sock.c`, `build.mk`: send the pieces, repeat lost ones, send "keep", report progress. ETA's service may not read the user's folders, so ETA
  Player and the command open the file and hand it over.
- `mac/CLI`: `eta rx update <file>`, for tests.

**`eta`** (the ETA session)
- `mac/App/ETAPlayer.swift`: the Pi's version, choosing or dropping the file, the yes, progress, and the results in plain words.

**`beta-os`** (this session)
- `rx/main.c`: collect the pieces, answer. The rules themselves are in `lyte-os/rx/eta.c` and `eta.h`, shared with Lyte OS; the links to `lyte-os` and `eta-protocol` move.
- `kernel/music.c`: memory for 16 MB, only used during an update and handed to the receiver as an open file; check, write, read back, mark, trial, keep. The watchdog starts first.
- `kernel/again.h`: name place a or b. `kernel/make-small-card.sh`: the two places and the second partition. `kernel/build.sh`: the new files and the version, which the system doesn't
  know today.
- `kernel/music-test.sh`, `kernel/card-test.py`, `.github/workflows/kernel.yml`, `card.yml`: the tests above, with the test key.
- A new workflow or command for releases: make the card, make the update file, sign it. Today that is done by hand.
- `docs/music-card.md`, `README.md`, `NOTICE.md`: how to use it, and the new parts' licences.

**`lyte-os`** (the Lyte OS session)
- `rx/eta.c`, `rx/eta.h`: the shared rules. `rx/main.c`, `init/starter.c`: as for βETA OS. `kernel/lyte.config`: SD card and FAT; `build.sh`: the check that forbids them, and the two places.
  `boot/config.txt`, `boot/tryboot.txt` (new). `tests/`: as above.

**Order:** the proofs; the protocol; βETA OS with `eta rx update`; ETA Player's window; Lyte OS. All of it in pre-releases first. A normal release needs an update and a failed update on
the real Pi, and the owner's yes.
