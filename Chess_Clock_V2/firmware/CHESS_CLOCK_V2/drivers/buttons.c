/* buttons.c - see buttons.h. A reading must stay the same for DEBOUNCE_MS before it counts. */
#include "buttons.h"
#include "app_config.h"

void buttons_reset(buttons_t *b) { b->stable = 0; b->candidate = 0; b->same_ms = 0; b->both_ms = 0; }

buttons_event_t buttons_update(buttons_t *b, uint8_t raw, uint16_t dt_ms) {
  buttons_event_t ev = { 0, 0 };
  if (raw != b->candidate) { b->candidate = raw; b->same_ms = 0; }
  else if (b->same_ms < 0xFFFFu - dt_ms) b->same_ms += dt_ms;

  if (b->same_ms >= DEBOUNCE_MS && b->candidate != b->stable) {
    ev.pressed = (uint8_t)(b->candidate & (uint8_t)~b->stable);   /* new presses only */
    b->stable = b->candidate;
  }
  if (b->stable == (BTN_LEFT | BTN_RIGHT)) { if (b->both_ms < 0xFFFFu - dt_ms) b->both_ms += dt_ms; }
  else b->both_ms = 0;
  ev.both_ms = b->both_ms;
  return ev;
}

#ifdef __AVR__
#include "board.h"
void buttons_init(void) { DDRB &= (uint8_t)~(_BV(BTN_LEFT_PIN) | _BV(BTN_RIGHT_PIN)); }
uint8_t buttons_read_raw(void) {                 /* active low */
  uint8_t p = PINB, r = 0;
  if (!(p & _BV(BTN_LEFT_PIN)))  r |= BTN_LEFT;
  if (!(p & _BV(BTN_RIGHT_PIN))) r |= BTN_RIGHT;
  return r;
}
#endif
