/* Host tests: debounce, press edges, both-held timer. Build/run: make test */
#include <stdio.h>
#include "buttons.h"
#include "app_config.h"
static int runs, fails;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static buttons_event_t run(buttons_t *b, uint8_t raw, unsigned ms, uint8_t *presses) {
  buttons_event_t ev = { 0, 0 };
  for (unsigned i = 0; i < ms; i++) { ev = buttons_update(b, raw, 1); if (presses) *presses |= ev.pressed; }
  return ev;
}

int main(void) {
  buttons_t b; uint8_t p = 0;
  buttons_reset(&b);
  /* bounce shorter than DEBOUNCE_MS is ignored */
  for (int i = 0; i < 10; i++) { run(&b, BTN_LEFT, 3, &p); run(&b, 0, 2, &p); }
  CHECK(p == 0);
  /* a steady press counts exactly once */
  p = 0; run(&b, BTN_LEFT, DEBOUNCE_MS + 50, &p);
  CHECK(p == BTN_LEFT);
  p = 0; run(&b, BTN_LEFT, 200, &p);
  CHECK(p == 0);
  /* release then other button */
  run(&b, 0, 50, NULL);
  p = 0; run(&b, BTN_RIGHT, 50, &p);
  CHECK(p == BTN_RIGHT);
  /* both held: timer grows, resets on release */
  buttons_event_t ev = run(&b, BTN_LEFT | BTN_RIGHT, 1000 + DEBOUNCE_MS, NULL);
  CHECK(ev.both_ms >= 999 && ev.both_ms <= 1001);
  ev = run(&b, 0, 50, NULL);
  CHECK(ev.both_ms == 0);
  printf("buttons: %d/%d passed\n", runs - fails, runs);
  return fails != 0;
}
