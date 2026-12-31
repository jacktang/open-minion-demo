# Firmware rules

- **Logic stays testable** (medium). Decisions belong in `firmware/alarm.h` with no Arduino
  dependencies. `firmware.ino` only does I/O.
- **The loop does not block** (medium). No new `delay()` longer than 500 ms, and no wait
  that can last forever.
- **Serial output is a contract** (high). Keep `ready` at start-up and
  `temp_dC=<tenths> alarm=<0|1>` for every reading, because the scenarios match them.
- **No float for temperatures** (low). Use integer tenths of a degree.
- **A changed threshold or pin needs a scenario** (medium). Look for it in `tests/scenarios/`.
