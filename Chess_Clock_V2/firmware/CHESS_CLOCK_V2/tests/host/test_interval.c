/* Host tests: the buzz/silence cycle, setting selection, start/stop.
 * Build/run: make test */
#include <stdio.h>
#include "interval.h"
#include "app_config.h"
static int runs, fails;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static buttons_event_t none(void)      { buttons_event_t e = { 0, 0 }; return e; }
static buttons_event_t press(uint8_t m){ buttons_event_t e = { m, 0 }; return e; }

/* Advance ms in 1 ms steps with no buttons. Returns how many of those ms the tone was on. */
static unsigned advance(interval_t *iv, unsigned ms, unsigned *status_on)
{
  unsigned tone = 0;
  for (unsigned i = 0; i < ms; i++) {
    interval_out_t o = interval_update(iv, none(), 1);
    if (o.tone) tone++;
    if (status_on && o.led_status) (*status_on)++;
  }
  return tone;
}

int main(void)
{
  interval_t iv;

  /* --- starts idle, silent --- */
  interval_init(&iv, 0);
  CHECK(iv.state == IV_IDLE);
  CHECK(interval_seconds(&iv) == 10u);
  CHECK(advance(&iv, 5000, NULL) == 0u);

  /* --- power-up confirms the setting on D5 --- */
  interval_init(&iv, 2);
  CHECK(iv.blink_left == 3u);          /* setting index 2 -> three blinks */
  CHECK(interval_seconds(&iv) == 30u);

  /* --- run button starts a buzz of exactly IV_BUZZ_MS --- */
  interval_init(&iv, 0);
  {
    interval_out_t o = interval_update(&iv, press(BTN_RUN), 0);
    CHECK(o.tone == 1u);
    CHECK(o.led_status == 1u);
  }
  CHECK(advance(&iv, IV_BUZZ_MS - 1u, NULL) == IV_BUZZ_MS - 1u);
  CHECK(iv.state == IV_BUZZ);
  advance(&iv, 1, NULL);
  CHECK(iv.state == IV_SILENT);

  /* --- then silent for exactly the selected interval --- */
  CHECK(advance(&iv, 10u * 1000u - 1u, NULL) == 0u);
  CHECK(iv.state == IV_SILENT);
  advance(&iv, 1, NULL);
  CHECK(iv.state == IV_BUZZ);

  /* --- repeats indefinitely: five full cycles, tone on exactly 3 s each --- */
  interval_init(&iv, 0);
  interval_update(&iv, press(BTN_RUN), 0);
  {
    unsigned status = 0;
    unsigned tone = advance(&iv, 5u * (IV_BUZZ_MS + 10u * 1000u), &status);
    CHECK(tone == 5u * IV_BUZZ_MS);
    CHECK(status == 5u * (IV_BUZZ_MS + 10u * 1000u));   /* D4 solid throughout */
  }

  /* --- no drift when dt lands mid-phase (remainder is carried) --- */
  interval_init(&iv, 0);
  interval_update(&iv, press(BTN_RUN), 0);
  {
    unsigned tone = 0;
    for (unsigned i = 0; i < (5u * (IV_BUZZ_MS + 10000u)) / 7u; i++) {
      interval_out_t o = interval_update(&iv, none(), 7);
      if (o.tone) tone += 7;
    }
    CHECK(tone >= 5u * IV_BUZZ_MS - 14u && tone <= 5u * IV_BUZZ_MS + 14u);
  }

  /* --- run button stops it --- */
  interval_init(&iv, 0);
  interval_update(&iv, press(BTN_RUN), 0);
  advance(&iv, 1500, NULL);
  {
    interval_out_t o = interval_update(&iv, press(BTN_RUN), 1);
    CHECK(o.tone == 0u);
    CHECK(o.led_status == 0u);
    CHECK(iv.state == IV_IDLE);
  }
  CHECK(advance(&iv, 60000, NULL) == 0u);

  /* --- setting button cycles 10 -> 20 -> 30 -> 10 and asks to be saved --- */
  interval_init(&iv, 0);
  {
    interval_out_t o = interval_update(&iv, press(BTN_SETTING), 1);
    CHECK(o.setting_changed == 1u);
    CHECK(interval_seconds(&iv) == 20u);
    CHECK(iv.blink_left == 2u);
  }
  interval_update(&iv, press(BTN_SETTING), 1);
  CHECK(interval_seconds(&iv) == 30u);
  interval_update(&iv, press(BTN_SETTING), 1);
  CHECK(interval_seconds(&iv) == 10u);

  /* --- setting button is ignored while running --- */
  interval_init(&iv, 0);
  interval_update(&iv, press(BTN_RUN), 0);
  {
    interval_out_t o = interval_update(&iv, press(BTN_SETTING), 1);
    CHECK(o.setting_changed == 0u);
    CHECK(interval_seconds(&iv) == 10u);
    CHECK(iv.state == IV_BUZZ);
  }

  /* --- an out-of-range stored setting falls back to the first --- */
  interval_init(&iv, 99);
  CHECK(iv.setting == 0u);
  CHECK(interval_seconds(&iv) == 10u);

  printf("test_interval: %d checks, %d failures\n", runs, fails);
  return fails ? 1 : 0;
}
