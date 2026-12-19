/* timebase.h - 1 ms tick from Timer0 (CTC, CK/64, OCR0A = 124 at 8 MHz), trimmed per unit by
 * app/timekeep.c using the EEPROM record. Same setup as the chess-clock-drift work. */
#ifndef TIMEBASE_H
#define TIMEBASE_H
#include <stdint.h>
void timebase_init(int32_t trim_ppm);
uint32_t timebase_ms(void);    /* corrected ms since boot, safe to call from the main loop */
#endif
