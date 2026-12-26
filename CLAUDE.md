# βETA OS: project rules

- Research: can FreeBSD do Lyte OS's job on a Raspberry Pi 4? It may fail; an honest "no" with reasons is a result.
- The user is ETA Audio. Use short, plain, non-technical language. They like small tests they can run themselves in under 5 minutes.
- Wanted by the user: a hardened kernel, compiled into one file, loaded into memory, with all that makes Lyte OS good.
- Work the EGM way (https://github.com/google/elephant-goldfish-model): design, review by fresh sessions, the user's approval, then code. The draft design is `docs/designs/beta-os.md`.
- Nobody expects it to sound different. Never claim it does.
- Record as you go: every try goes into `ETA-git-history/beta-os/docs/results/` on the owner's Desktop with its numbers, failed ones and our own mistakes too, never on GitHub. Nothing is dropped because it failed.
- Say what was read, what ran in an emulator, and what only the real Pi can prove.
- Never put email addresses, real names, computer user names, IP or MAC addresses in commits, files or requests to outside services.
- Commit as `ETA Audio <361787505+etaaudio@users.noreply.github.com>`; end commit messages with `Co-Authored-By: Claude Code <noreply@anthropic.com>`.
- Use `gh` for GitHub. Never ask for or type the user's passwords. Releases need the user's explicit yes.
- Test images go on a SPARE SD card, never the user's ODE or Lyte OS card. Have the user confirm the disk before writing it.
- Don't copy Linux code here (GPL). Lyte OS's own MIT code is fine.
