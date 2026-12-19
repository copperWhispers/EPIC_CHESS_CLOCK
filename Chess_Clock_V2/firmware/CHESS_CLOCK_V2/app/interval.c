/* interval.c - see interval.h. No I/O here: main.c maps the outputs to pins. */
#include "interval.h"
#include "app_config.h"

static const uint8_t IV_SECONDS[IV_SETTING_COUNT] = IV_SECONDS_TABLE;

uint8_t interval_seconds(const interval_t *iv)
{
  return IV_SECONDS[iv->setting < IV_SETTING_COUNT ? iv->setting : 0u];
}

void interval_show_setting(interval_t *iv)
{
  iv->blink_left = (uint8_t)(iv->setting + 1u);
  iv->blink_on   = 1u;
  iv->blink_ms   = 0u;
}

void interval_init(interval_t *iv, uint8_t setting)
{
  iv->state    = IV_IDLE;
  iv->setting  = setting < IV_SETTING_COUNT ? setting : 0u;
  iv->phase_ms = 0u;
  interval_show_setting(iv);
}

/* Advance the confirm blink. Returns the LED level it wants. */
static uint8_t blink_step(interval_t *iv, uint32_t dt_ms)
{
  uint16_t span;

  if (iv->blink_left == 0u) return 0u;

  iv->blink_ms = (uint16_t)(iv->blink_ms + (dt_ms > 0xFFFFu ? 0xFFFFu : dt_ms));
  span = iv->blink_on ? IV_BLINK_ON_MS : IV_BLINK_OFF_MS;

  if (iv->blink_ms >= span) {
    iv->blink_ms = 0u;
    if (iv->blink_on) {
      iv->blink_on = 0u;
    } else {
      iv->blink_on = 1u;
      iv->blink_left--;
      if (iv->blink_left == 0u) return 0u;
    }
  }
  return iv->blink_left ? iv->blink_on : 0u;
}

interval_out_t interval_update(interval_t *iv, buttons_event_t btn, uint32_t dt_ms)
{
  interval_out_t out = { 0u, 0u, 0u, 0u };
  uint32_t limit;

  /* BTN_LEFT (SW6, PB0): run / stop. Works in every state. */
  if (btn.pressed & BTN_RUN) {
    if (iv->state == IV_IDLE) {
      iv->state      = IV_BUZZ;
      iv->phase_ms   = 0u;
      iv->blink_left = 0u;        /* abandon any confirm blink */
    } else {
      iv->state      = IV_IDLE;
      iv->phase_ms   = 0u;
    }
  }

  /* BTN_RIGHT (SW7, PB2): pick the silent interval. Idle only, so it can
   * never disturb a cycle that is already running. */
  if ((btn.pressed & BTN_SETTING) && iv->state == IV_IDLE) {
    iv->setting = (uint8_t)((iv->setting + 1u) % IV_SETTING_COUNT);
    interval_show_setting(iv);
    out.setting_changed = 1u;
  }

  if (iv->state == IV_IDLE) {
    out.led_cue = blink_step(iv, dt_ms);
    return out;
  }

  iv->phase_ms += dt_ms;
  limit = (iv->state == IV_BUZZ)
            ? (uint32_t)IV_BUZZ_MS
            : (uint32_t)interval_seconds(iv) * 1000ul;

  if (iv->phase_ms >= limit) {
    iv->phase_ms -= limit;              /* carry the remainder: no drift */
    iv->state = (iv->state == IV_BUZZ) ? IV_SILENT : IV_BUZZ;
  }

  out.led_status = 1u;
  out.tone       = (iv->state == IV_BUZZ);
  out.led_cue    = out.tone;
  return out;
}
