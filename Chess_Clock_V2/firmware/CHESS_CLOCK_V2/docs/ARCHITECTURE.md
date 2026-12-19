# Chess clock V2: architecture (v0.1, PROVISIONAL)

## Hardware (traced from hw/chess_clock_V2.kicad_sch)
ATtiny85-20S (8 KB flash, 512 B RAM, 512 B EEPROM), internal 8 MHz RC (no crystal on the board).
12 V in -> B340A reverse-protection diode -> SW1 rocker -> 12 V rail (12_PWR = amp PVCC) -> L78L05 -> 5 V (MCU).
TPA3138D2 class-D amp, right channel only (left inputs grounded), GAIN_SEL/MODE_SEL to GND, SD pulled up
(always on), output through ferrite beads to a SpeakON NL2. ISP pads for MOSI/MISO/SCK/RESET/5V/GND.

| Function | Peripheral | Pin | Board parts | Notes |
|---|---|---|---|---|
| Tone out | Timer1 PWM, OC1B | PB4 (pin 3) | R29 26k -> RV1 pot -> C28 100n -> amp RINP | net ATTINY85_PWM_OUT; pitch = OCR1C, loudness = duty |
| Left button | GPIO in | PB0 (pin 5) | SW6 to GND, R42 10k pull-up | also ISP MOSI |
| Right button | GPIO in | PB2 (pin 7) | SW7 to GND, R43 10k pull-up | also ISP SCK |
| Status LED | GPIO out | PB3 (pin 2) | D4 + R41 1k | net named START_STOP |
| Cue LED | GPIO out | PB1 (pin 6) | D5 + R44 1k | also ISP MISO |
| Reset | RESET | PB5 (pin 1) | SW5 to GND, R40 10k pull-up | hardware reset; keep RSTDISBL off |
| Power LED | - | - | D3 + R38 4k7 on 12 V | not on the MCU |

## Software layers
```
app/      main.c (superloop), clock_game.c (rules), cues.c (cues), timekeep.c   portable C except main.c
drivers/  buttons, leds, tone, timebase                                       register level
bsp/      attiny85/board.h                                                     pins only
```
Interrupts: TIMER0_COMPA every 1 ms (tk_tick, one add). That's the only ISR. Timer1 drives PB4 in hardware,
so changing pitch never touches Timer0 or the drift trim. The loop runs once per ms: buttons -> clock_game ->
motif player (10 ms steps) -> LEDs.

Budget (avr-gcc 14.1, -Os): 5672 B flash (69 %), 0 B data, 20 B bss + stack (game state lives on main's stack, ~60 B).
