/* main.c - chess club interval timer, ATtiny85-20S.
 *
 * Tone on for 3 s, silent for 10/20/30 s, repeating until stopped.
 * See Chess_Clock_V2.docx for the requirement this implements.
 *
 *   SW6  PB0  run / stop            D4  PB3  solid while running
 *   SW7  PB2  pick interval         D5  PB1  on during buzz, blinks the setting
 *   SW5  PB5  hardware reset        PB4      tone out -> R29 -> RV1 -> TPA3138
 *
 * PB0/PB1/PB2/PB5 are also the ISP lines. Do not hold a button while flashing. */
#include <avr/io.h>
#include <avr/eeprom.h>
#include <avr/interrupt.h>

#include "board.h"
#include "app_config.h"
#include "buttons.h"
#include "leds.h"
#include "tone.h"
#include "timebase.h"
#include "timekeep.h"
#include "interval.h"

static int32_t trim_load(void)
{
  uint8_t rec[TK_EE_LEN];
  int32_t ppm = 0;

  eeprom_read_block(rec, (const void *)0, TK_EE_LEN);
  if (tk_trim_unpack(rec, &ppm) != 0) ppm = 0;   /* blank or bad CRC */
  return ppm;
}

static uint8_t setting_load(void)
{
  uint8_t s = eeprom_read_byte((const uint8_t *)EE_SETTING_ADDR);
  return s < IV_SETTING_COUNT ? s : 0u;          /* blank EEPROM reads 0xFF */
}

int main(void)
{
  buttons_t  btn;
  interval_t iv;
  uint32_t   last;
  uint8_t    tone_is_on = 0u;

  leds_init();
  buttons_init();
  tone_init();
  timebase_init(trim_load());

  buttons_reset(&btn);
  interval_init(&iv, setting_load());

  sei();
  last = timebase_ms();

  for (;;) {
    uint32_t now = timebase_ms();
    uint32_t dt  = now - last;            /* correct across the 32-bit wrap */
    interval_out_t out;
    buttons_event_t ev;

    if (dt == 0u) continue;
    last = now;

    ev  = buttons_update(&btn, buttons_read_raw(), (uint16_t)(dt > 0xFFFFu ? 0xFFFFu : dt));
    out = interval_update(&iv, ev, dt);

    if (out.tone != tone_is_on) {
      tone_is_on = out.tone;
      if (tone_is_on) tone_on(TONE_HZ, TONE_DUTY_PCT);
      else            tone_off();
    }

    led_status(out.led_status);
    led_cue(out.led_cue);

    if (out.setting_changed) {
      eeprom_update_byte((uint8_t *)EE_SETTING_ADDR, iv.setting);
    }
  }
}
