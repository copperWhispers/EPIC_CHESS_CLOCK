/* leds.h - the two MCU LEDs: D4 status (PB3, net START_STOP) and D5 cue (PB1). */
#ifndef LEDS_H
#define LEDS_H
#include <stdint.h>
void leds_init(void);
void led_status(uint8_t on);
void led_cue(uint8_t on);
#endif
