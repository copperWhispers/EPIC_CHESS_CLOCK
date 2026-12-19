/* Host tests: the Q8.24 trim step and the EEPROM trim record. Build/run: make test */
#include <stdio.h>
#include "timekeep.h"
static int runs, fails;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

int main(void)
{
  tk_state_t s;
  uint8_t rec[TK_EE_LEN];
  int32_t ppm;

  /* 1 ms tick, no trim: 1000 ticks = 1000 ms exactly */
  CHECK(tk_init(&s, 1, 1, 0) == 0);
  for (int i = 0; i < 1000; i++) tk_tick(&s);
  CHECK(tk_ms(&s) == 1000u);

  /* +10000 ppm (1 %) stretches each tick: 1000 ticks ~ 1010 ms.
   * Allow 1 ms: at +1 % the accumulator holds 1009 whole ms with
   * 0.99999 ms still pending in the fraction, which is correct. */
  CHECK(tk_init(&s, 1, 1, 10000) == 0);
  for (int i = 0; i < 1000; i++) tk_tick(&s);
  CHECK(tk_ms(&s) >= 1009u && tk_ms(&s) <= 1010u);

  /* -10000 ppm shortens it by the same proportion */
  CHECK(tk_init(&s, 1, 1, -10000) == 0);
  for (int i = 0; i < 1000; i++) tk_tick(&s);
  CHECK(tk_ms(&s) >= 989u && tk_ms(&s) <= 990u);

  /* trim beyond the limit is refused */
  CHECK(tk_init(&s, 1, 1, TK_TRIM_LIMIT + 1) == -1);

  /* EEPROM record round-trips */
  tk_trim_pack(-12345, rec);
  CHECK(tk_trim_unpack(rec, &ppm) == 0);
  CHECK(ppm == -12345);

  /* a corrupted record is rejected */
  rec[3] ^= 0xFFu;
  CHECK(tk_trim_unpack(rec, &ppm) != 0);

  /* blank EEPROM is rejected */
  for (unsigned i = 0; i < TK_EE_LEN; i++) rec[i] = 0xFFu;
  CHECK(tk_trim_unpack(rec, &ppm) != 0);

  printf("test_timekeep: %d checks, %d failures\n", runs, fails);
  return fails ? 1 : 0;
}
