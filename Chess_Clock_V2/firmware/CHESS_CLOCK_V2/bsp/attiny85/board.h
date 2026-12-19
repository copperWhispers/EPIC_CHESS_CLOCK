/* board.h - every ATtiny85 pin on the chess clock V2 board, traced from hw/chess_clock_V2.kicad_sch.
 * Buttons are active low (10k pull-up to 5 V, switch to GND). LEDs are active high (1k to GND).
 * PB0/PB1/PB2/PB5 are also the ISP lines: don't hold a button while flashing. */
#ifndef BOARD_H
#define BOARD_H
#include <avr/io.h>

#define F_CPU_HZ        8000000UL  /* internal RC, CKDIV8 fuse cleared (see `make fuses`) */

#define BTN_LEFT_PIN    PB0   /* SW6, net MOSI (pin 5), R42 pull-up */
#define BTN_RIGHT_PIN   PB2   /* SW7, net SCK  (pin 7), R43 pull-up */
/* SW5 sits on RESET (PB5, pin 1, R40 pull-up): a hardware reset button, not readable by firmware. */

#define LED_STATUS_PIN  PB3   /* D4, net START_STOP (pin 2) via R41 1k */
#define LED_CUE_PIN     PB1   /* D5, net MISO (pin 6) via R44 1k */
/* D3 is the 12 V power LED (R38 4k7); not on the MCU. */

#define TONE_PIN        PB4   /* OC1B, net ATTINY85_PWM_OUT (pin 3) -> R29 26k -> RV1 volume -> C28 -> TPA3138 RINP */
#endif
