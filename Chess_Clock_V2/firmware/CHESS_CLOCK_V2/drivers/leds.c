/* leds.c - see leds.h. Active high, 1k series resistors on the board. */
#include <avr/io.h>
#include "leds.h"
#include "board.h"

void leds_init(void) { DDRB |= _BV(LED_STATUS_PIN) | _BV(LED_CUE_PIN); }
void led_status(uint8_t on) { if (on) PORTB |= _BV(LED_STATUS_PIN); else PORTB &= (uint8_t)~_BV(LED_STATUS_PIN); }
void led_cue(uint8_t on)    { if (on) PORTB |= _BV(LED_CUE_PIN);    else PORTB &= (uint8_t)~_BV(LED_CUE_PIN); }
