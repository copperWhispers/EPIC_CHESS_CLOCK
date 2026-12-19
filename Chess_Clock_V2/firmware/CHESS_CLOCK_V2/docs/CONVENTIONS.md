# Shared conventions (bpeos-synth, BCI, chess-clock-v2)
Same in all three projects so moving between them costs nothing.

- **Folders:** `app/` (main.c + portable logic), `drivers/` (one peripheral each), `bsp/<board>/board.h`
  (every pin in one place), `config/app_config.h` (every tunable), `startup/`, `linker/`, `rtos/`,
  `tests/host/`, `docs/` (ARCHITECTURE.md, CONVENTIONS.md), `hw/` (schematic as received).
- **Files:** `drivers/<thing>.c/.h`, `app/main.c`, `tests/host/test_<module>.c`. Functions are
  `<module>_<verb>()`, e.g. `buttons_update()`, `tone_on()`.
- **Make targets:** `all flash term ocd gdb test clean` (ATtiny adds `fuses`; its `term` only prints a note
  and `ocd`/`gdb` use simavr). `bear -- make` for clangd. Build output in `build/`.
- **Warnings:** `-Wall -Wextra -Werror` on target and host builds.
- **Comments:** every file opens with `/* name.c - what it does / see name.h */`; short comments only where
  they explain a number or a why (register values, timings).
- **Logic vs hardware:** rules and maths are plain C with no register access, so `make test` runs them on the PC.
- **README sections, in order:** title, Setup, Build/flash/watch, What you should see, Controls,
  Where to start editing, Troubleshooting, Layout.
- **Status:** drafts are marked PROVISIONAL until reviewed; CHANGELOG.md records each version.

| | bpeos-synth | BCI | chess-clock-v2 |
|---|---|---|---|
| MCU | STM32F446 (Nucleo) | STM32F446 (Nucleo) | ATtiny85 |
| Toolchain | arm-none-eabi-gcc, OpenOCD | arm-none-eabi-gcc, OpenOCD | avr-gcc, avrdude |
| Scheduling | FreeRTOS | FreeRTOS | superloop + timer ISR |
| Console | USART2 115200 | USART2 115200 | none (LEDs) |
