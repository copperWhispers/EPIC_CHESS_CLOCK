/* tone.c - see tone.h. PWM period = prescale * (OCR1C + 1) cycles. cue_t1_div() works out the
 * CTC *toggle* divider (half that period), so asking it for hz/2 gives the PWM settings for hz. */
#include <avr/io.h>
#include "tone.h"
#include "board.h"


/* Timer1 CTC toggle divider: finds the prescaler and OCR1C giving the closest
 * frequency to hz. Returns the achieved frequency, or 0 if out of range. */
static uint32_t t1_div(uint32_t f_cpu, uint32_t hz, uint8_t *cs, uint8_t *ocr)
{
    if (hz == 0u || f_cpu == 0u || hz > f_cpu / 4u) return 0u;
    for (uint8_t c = 1u; c <= 15u; c++) {
        uint32_t dh = (2ul << (c - 1u)) * hz;
        uint32_t n  = (f_cpu + dh / 2u) / dh;
        if (n <= 256u) {
            uint32_t div;
            if (n < 2u) return 0u;
            div = 2ul << (c - 1u);
            *cs = c; *ocr = (uint8_t)(n - 1u);
            return (f_cpu + div * n / 2u) / (div * n);
        }
    }
    return 0u;
}

void tone_init(void) { DDRB |= _BV(TONE_PIN); PORTB &= (uint8_t)~_BV(TONE_PIN); tone_off(); }

void tone_on(uint16_t hz, uint8_t duty_pct) {
  uint8_t cs, ocr;
  if (duty_pct < 5u) duty_pct = 5u;
  if (duty_pct > 50u) duty_pct = 50u;
  if (!t1_div(F_CPU, (uint32_t)hz / 2u, &cs, &ocr)) return;
  TCCR1 = 0;                                         /* stop Timer1 only */
  TCNT1 = 0;
  OCR1C = ocr;                                       /* TOP = period */
  OCR1B = (uint8_t)(((uint16_t)ocr + 1u) * duty_pct / 100u);
  GTCCR = (uint8_t)((GTCCR & ~(_BV(COM1B1) | _BV(COM1B0))) | _BV(PWM1B) | _BV(COM1B1));
  TCCR1 = (uint8_t)(_BV(CTC1) | cs);
}

void tone_off(void) {
  TCCR1 = 0;
  GTCCR &= (uint8_t)~(_BV(PWM1B) | _BV(COM1B1) | _BV(COM1B0));   /* give the pin back to PORTB */
  PORTB &= (uint8_t)~_BV(TONE_PIN);
}
