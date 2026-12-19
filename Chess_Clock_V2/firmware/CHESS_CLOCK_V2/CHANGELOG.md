# Changelog

## V2 — interval timer

- Replaced the two-player chess-clock app layer with the interval timer
  the requirements document specifies: 3 s tone, 10/20/30 s silence,
  repeating.
- Removed `app/clock_game.*` and `app/cues.*`. The Timer1 divider search
  moved into `drivers/tone.c` as a static helper.
- Interval setting persists at EEPROM address 7; the timekeeping trim
  record keeps addresses 0–6.
- Phase remainder is carried across transitions, so the cycle does not
  drift when a loop iteration overshoots.
- Added `tests/host/test_interval.c` (30 checks) and
  `tests/host/test_timekeep.c` (11 checks).
- Flash use 5672 → 3014 bytes.
- Default programmer changed to Arduino-as-ISP on /dev/ttyACM0.

Unchanged: drivers, BSP, build system, timekeeping core.
