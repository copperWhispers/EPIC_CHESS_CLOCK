# Chess club interval timer — V2

ATtiny85-20S. Tone on for 3 s, silent for a selectable 10 / 20 / 30 s,
repeating until stopped.

Requirement source: `Chess_Clock_V2.docx`.

**Note on scope.** An earlier firmware draft in this folder implemented a
two-player Fischer chess clock (5:00 + 3 s, White/Black buttons, flag
fall). That is a different product from the one the requirements
document specifies and from the v1 prototype the club directors
approved. This firmware implements the interval timer. The drivers,
build system and timekeeping core from that draft are kept unchanged.

## Operation

| Control | Function |
|---|---|
| SW6 (PB0) | Run / stop. Works at any time. |
| SW7 (PB2) | Pick the interval: 10 → 20 → 30 s. Idle only. |
| SW5 (PB5) | Hardware reset. |
| D4 (PB3) | Solid while running. |
| D5 (PB1) | On during each buzz. Blinks 1 / 2 / 3 to confirm the interval. |

At power-up D5 blinks the interval restored from EEPROM. SW7 is ignored
while running, so it cannot disturb a cycle in progress.

## Build and flash

    make            # build, ~3.0 kB of 8 kB
    make test       # host tests: buttons, interval logic, timekeeping
    make fuses      # once per chip
    make flash

Default programmer is Arduino-as-ISP on `/dev/ttyACM0`. For the FT232R
bitbang probe:

    make flash PROGRAMMER=ft232r_cts PORT=usb \
      AVRDUDE_EXTRA="-C +ft232r-cts.conf"

Board is self-powered from 12 V through the L78L05. **Do not connect the
programmer's VCC** — five wires only: RESET, MOSI, MISO, SCK, GND.

PB0, PB1, PB2 and PB5 are the ISP lines. Do not hold a button while
flashing.

## Calibration

The internal RC is ±10 % from the factory, typically 1–2 % at fixed 5 V
and room temperature. `app/timekeep.c` applies a per-unit trim in ppm
from a CRC'd record at EEPROM address 0.

1. Probe PB4 during a buzz. Nominal is `TONE_HZ` (2700 Hz).
2. `trim_ppm = (nominal / measured - 1) × 1e6`, so a clock running fast
   gives a negative trim.
3. Write the record to EEPROM address 0 and re-check a 30 s interval
   against a stopwatch.

Blank or corrupt record means trim 0 — the unit still works, just
uncalibrated.

## Tunables

All in `config/app_config.h`:

| Define | Purpose |
|---|---|
| `IV_BUZZ_MS` | Tone duration, 3000 |
| `IV_SECONDS_TABLE` | Selectable intervals, `{10, 20, 30}` |
| `IV_SETTING_COUNT` | Must match the table length |
| `BTN_RUN` / `BTN_SETTING` | Swap these if the buttons are reversed |
| `TONE_HZ` | 2700, near peak ear sensitivity |
| `TONE_DUTY_PCT` | Firmware level trim; RV1 sets overall volume |

## Layout

    app/        interval.c   buzz/silence state machine (pure C)
                timekeep.c   Q8.24 trim + EEPROM record
                main.c       pin mapping and superloop
    drivers/    buttons, leds, tone, timebase
    bsp/        attiny85/board.h — pin map traced from the schematic
    config/     app_config.h — every tunable
    tests/host/ runs on the box, no hardware needed
