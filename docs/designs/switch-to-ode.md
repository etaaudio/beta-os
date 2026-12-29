# Switch to ODE from ETA Player

**Status:** βETA OS's part is built and tested in the emulator. ETA's parts, listed below, are still to do. Nobody has tried it on a real Pi yet.

**The problem.** A card can hold βETA OS and ODE. ODE has a button that goes back to βETA OS. βETA OS had nothing for the other way: ODE stayed on the card, but nobody could start it.

**What it does.** βETA OS tells ETA that ODE is on the card. ETA Player can then offer "Switch to ODE". After a yes, the Pi restarts into ODE and stays there.

## How ODE stays

βETA OS does **not** write `autoboot.txt`. It asks the Pi to start ODE **once**, exactly as after the installation. ODE writes `autoboot.txt` by itself at each of its starts, once it is up and has a network (`web/features/betaos.py` in ODE). From then on the Pi starts ODE.

If βETA OS wrote the file and ODE then didn't start, the card would have to come out. This way, switching the Pi off and on brings βETA OS back.

| What happens | What the Pi does |
|---|---|
| ODE comes up with a network | ODE stays |
| ODE was up, but ETA is switched off on it | ODE stays. The way back is on ODE's page: System → βETA OS |
| ODE doesn't start, or finds no network within 15 minutes | Switch the Pi off and on: βETA OS is back, and ODE can be tried again |
| The power goes before ODE is up | βETA OS starts |
| ODE isn't on the card, only half of it is there, or its parts were changed | βETA OS refuses, and nothing changes |
| βETA OS is on trial, or ODE still waits for its first start | βETA OS refuses, for now |
| Music plays, or an update is coming in | βETA OS refuses, without reading or writing the card |

- **Only signed systems.** ODE's files were checked against the signature when they were installed. When a new file with ODE begins to overwrite them, the card now notes that ODE isn't whole, until all of the new one is checked. ODE's own later updates are checked by ODE.
- **What is written.** Only the usual lines in `RESULTS.TXT`, if ODE has stayed before. Otherwise also one sector, which notes how this start goes, for the "no way back" warning.
- **While music plays** nothing is added. The card is looked at when βETA OS starts and when somebody asks.
- **The receiver isn't believed.** It has no rights and only passes the wish on. The first program looks at the card itself.
- **Who can ask.** Any computer paired with the Pi, and the Pi pairs with every computer that asks. Somebody on the same network could switch the Pi to ODE, but not to anything else.

## What the other projects must add

The numbers and rules are in [`eta-update/update.md`](../../eta-update/update.md), "start the other system".

**eta-protocol**
1. `common/eta_proto.h`: `ETA_TAG_OTHER_SYSTEM = 0x33` (and `ETA_TAG_NO_WAY_BACK = 0x32`, still missing).
2. `common/eta_update.h`: `ETA_UPD_SWITCH = 5` in the list of steps.
3. `docs/SPEC.md`, next free revision: the tag in 6.3, OTHER_SYSTEM in CAPS and UPDATE in 7.1 and 7.2, and the rules in 7.5. `docs/status-socket.md`: the field and the command below.
4. When βETA OS moves to that version, the same names come out of its own `eta-update/common/eta_update.h`, or it won't compile.

**eta-sender** (`mac/Daemon/control.c`, `mac/Daemon/update.c`, `linux/eta-send/main.c`)
1. Read OTHER_SYSTEM where SYSTEM is read from CAPS. Take 1 to 15 characters of `a`–`z`, `0`–`9` and `-`, else nothing. Status: `"rx_other": "ode-os"`, or `""`. Every CAPS sets it anew.
2. A command, `rx switch ode-os`, on the socket and over XPC. Refuse it when `rx_other` isn't that name, or an update is running.
3. Close the own stream. Then send UPDATE with UPDATE_STEP 5 and OTHER_SYSTEM. Without an answer, repeat after 200 ms, and give up after 10 s. On BUSY, try again every second for 15 s.
4. On state 2, ask again after 0.5 s. On state 3, or 10 s of silence after a state 2, wait for the restart.
5. While waiting, up to 5 minutes, do not switch to any other receiver than the one meant. **ODE is another receiver to ETA:** it has its own DEVICE_ID and name. The switch worked when a receiver whose SYSTEM begins with `ode-os ` answers that didn't before the switch. Follow that one. **No answer doesn't mean that ODE failed:** ODE may be up with another player chosen on its page, with ETA off, or without a SYSTEM.
6. It failed when the old receiver answers again with a new epoch and SYSTEM `beta-os …`.
7. Status: `"switch": {"state": "asking" | "restarting" | "done" | "failed", "system": "ode-os", "error": null}`, or `null`.
8. Tests: a pretend receiver that offers it, one that doesn't, each refusal, a lost answer, ODE coming up under another DEVICE_ID, and βETA OS coming back.

**ETA Player**
1. Show "Switch to ODE" only while `rx_other` is `ode-os`.
2. Ask first: "Switch to ODE? The music stops and the Pi restarts. ODE then starts every time. You can go back on ODE's page: System → βETA OS."
3. If `rx_no_way_back` is true, add: "ODE didn't come up last time. If it doesn't show up within 5 minutes, switch the Pi off and on, and βETA OS is back."
4. Afterwards say one of: "ODE is running." / "ODE didn't start. βETA OS is running again." / "ETA can't reach the Pi. Open ODE's page: if it is there, ODE runs, and ETA may be switched off on it. If there is no page, switch the Pi off and on: βETA OS comes back, or ODE starts again."

**ODE:** nothing to change.

**βETA OS's own card:** it needs one ordinary update to a version with this in it. ODE stays on the card meanwhile.

## What was tested, and what wasn't

- **On any computer:** `kernel/trial-test.sh` (the card, with ODE's own file steps), `rx/update-test.sh` (the rules and what CAPS says).
- **In the emulator:** `kernel/other-test.sh` asks over the network: refused without ODE and on trial, then "written" and the restart. The emulator can't start part 3, so βETA OS comes back, which is the failed switch.
- **Only a real Pi 4 can show** ODE starting after a switch, staying, and coming back after a power cut.

## Tried and dropped

- **Noting every switch on the card.** The Pi has no clock of its own, so two stays could leave the same trace, and a good ODE was reported as failed. A test found it. Now a switch isn't noted once ODE has stayed.
- **Marking the old ODE as half written as soon as a new file began.** A file cancelled early, before it touched ODE, then hid a good ODE. A fresh review found it. Now the mark comes just before the first write.
