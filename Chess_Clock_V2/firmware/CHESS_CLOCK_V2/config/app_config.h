/* app_config.h - every tunable in one place (the host tests include this too).
 * Requirements source: Chess_Clock_V2.docx. */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Cycle: tone on for IV_BUZZ_MS, then silent for the selected interval,
 * repeating until stopped. */
#define IV_BUZZ_MS          3000u

/* Selectable silent intervals, seconds. The confirm blink count is the
 * index + 1, so keep this to three or four entries - more than four
 * blinks is hard to count. */
#define IV_SETTING_COUNT       3u
#define IV_SECONDS_TABLE    { 10u, 20u, 30u }

/* Button roles. SW6 is on PB0, SW7 on PB2 - swap these two lines if the
 * physical buttons turn out to be the other way round. */
#define BTN_RUN      BTN_LEFT      /* SW6: run / stop */
#define BTN_SETTING  BTN_RIGHT     /* SW7: pick the interval */

/* Setting-confirm blink on D5 */
#define IV_BLINK_ON_MS       120u
#define IV_BLINK_OFF_MS      220u

/* Buttons */
#define DEBOUNCE_MS           20u

/* Tone. 2.7 kHz sits near peak ear sensitivity and is where a small
 * driver actually moves air. RV1 sets the overall level; duty trims it
 * in firmware. Keep duty >= 5 and <= 50. */
#define TONE_HZ             2700u
#define TONE_DUTY_PCT         50u

/* EEPROM map: 0..6 is the timekeeping trim record (see app/timekeep.h),
 * so the saved interval setting goes after it. */
#define EE_SETTING_ADDR        7u

#endif
