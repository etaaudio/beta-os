**A test version, for trying whether receivers play in step.**

**New since 1.2.1**
- **It can play in sync with other receivers,** and join music that is already playing, with a sender that has it (ETA 1.2, not released yet). The first receiver plays every sample as it is. The others leave out or repeat one now and then to stay with it, so they aren't bit-perfect while several play. One Pi by itself plays as before.

**Shown so far:** on a computer, with ETA's own sender and pretend DACs: 8 to 24 millionths of a second apart. **Not on a real Pi yet.** Two different DACs may be further apart, as a DAC doesn't say how long it takes itself.

**Do you have a Pi with 1.2.0-beta.1 or later?** Update it from ETA Player with the `.update` file. If it doesn't start, the Pi goes back to the version before it by itself. Otherwise write `beta-os-1.2.2-beta.1-card.img.xz` to a **spare** SD card.

Licences and sources of the parts from others: `NOTICE.md`.
