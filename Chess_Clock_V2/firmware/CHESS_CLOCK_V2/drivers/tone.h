/* tone.h - square-wave tones on PB4 (OC1B) with Timer1 in PWM mode. Hardware drives the pin, no ISR.
 * Pitch = OCR1C + prescaler, loudness = duty (OCR1B). Timer0 (the timebase) is never touched. */
#ifndef TONE_H
#define TONE_H
#include <stdint.h>
void tone_init(void);
void tone_on(uint16_t hz, uint8_t duty_pct);   /* duty 5..50 % */
void tone_off(void);
#endif
