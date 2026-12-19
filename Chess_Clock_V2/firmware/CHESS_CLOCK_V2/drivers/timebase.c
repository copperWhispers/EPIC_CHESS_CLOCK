/* timebase.c - see timebase.h. The ISR only adds a fixed-point step (tk_tick). */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include "timebase.h"
#include "timekeep.h"

static tk_state_t tk;

ISR(TIMER0_COMPA_vect) { tk_tick(&tk); }

void timebase_init(int32_t trim_ppm) {
  tk_init(&tk, 1, 1, trim_ppm);                 /* bad trim -> 0 ppm */
  TCCR0A = _BV(WGM01);                          /* CTC */
  OCR0A  = 124;                                 /* 8 MHz / 64 / 125 = 1 kHz */
  TIMSK |= _BV(OCIE0A);
  TCCR0B = _BV(CS01) | _BV(CS00);               /* CK/64 */
}

uint32_t timebase_ms(void) {
  uint32_t t;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { t = tk_ms(&tk); }
  return t;
}
