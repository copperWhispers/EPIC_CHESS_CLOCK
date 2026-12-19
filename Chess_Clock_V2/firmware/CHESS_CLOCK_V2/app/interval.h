/* interval.h - the actual product rules: repeating buzz / silence cycle.
 *
 * Per Chess_Clock_V2.docx: tone ON for 3 s, OFF for a selectable 10/20/30 s,
 * repeating until stopped. One button runs/stops it, the other picks the
 * silent interval. Pure C (no I/O) so the host tests drive it directly. */
#ifndef INTERVAL_H
#define INTERVAL_H
#include <stdint.h>
#include "buttons.h"

enum { IV_IDLE, IV_BUZZ, IV_SILENT };

typedef struct {
  uint8_t  state;        /* IV_* */
  uint8_t  setting;      /* index into the interval table */
  uint32_t phase_ms;     /* ms elapsed in the current phase */
  uint8_t  blink_left;   /* setting-confirm blinks still to show */
  uint8_t  blink_on;     /* current level of the confirm blink */
  uint16_t blink_ms;     /* ms elapsed in the current blink half */
} interval_t;

typedef struct {
  uint8_t tone;            /* 1 = tone should be sounding */
  uint8_t led_status;      /* D4: solid while running */
  uint8_t led_cue;         /* D5: on during a buzz, blinks to confirm a setting */
  uint8_t setting_changed; /* 1 = persist the new setting this update */
} interval_out_t;

void interval_init(interval_t *iv, uint8_t setting);
/* One update: button events since the last call, then dt_ms of elapsed time. */
interval_out_t interval_update(interval_t *iv, buttons_event_t btn, uint32_t dt_ms);
/* Silent interval in seconds for the current setting. */
uint8_t interval_seconds(const interval_t *iv);
/* Start the 1/2/3 confirm blink without changing the setting (used at power-up). */
void interval_show_setting(interval_t *iv);
#endif
