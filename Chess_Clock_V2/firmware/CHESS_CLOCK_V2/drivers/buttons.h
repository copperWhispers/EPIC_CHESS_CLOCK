/* buttons.h - two player buttons: debounce, press edges, and a "both held" timer.
 * The logic part (buttons_update) is pure so the host tests can drive it. */
#ifndef BUTTONS_H
#define BUTTONS_H
#include <stdint.h>

#define BTN_LEFT   0x01u
#define BTN_RIGHT  0x02u

typedef struct {
  uint8_t stable;      /* debounced state, bit set = pressed */
  uint8_t candidate;   /* last raw reading */
  uint16_t same_ms;    /* how long the raw reading has stayed the same */
  uint16_t both_ms;    /* how long both buttons have been held (debounced) */
} buttons_t;

typedef struct {
  uint8_t pressed;     /* BTN_* bits that went down this update */
  uint16_t both_ms;    /* copy of the both-held time */
} buttons_event_t;

void buttons_reset(buttons_t *b);
/* raw: BTN_* bits currently pressed; dt_ms: time since the last call. */
buttons_event_t buttons_update(buttons_t *b, uint8_t raw, uint16_t dt_ms);

#ifdef __AVR__
void buttons_init(void);       /* PB0/PB2 inputs (external 10k pull-ups) */
uint8_t buttons_read_raw(void);
#endif
#endif
