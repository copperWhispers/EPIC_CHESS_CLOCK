/* timekeep.h - chess clock timekeeping core (portable C99, host + AVR).
 *
 * A periodic timer interrupt calls tk_tick() once per nominal tick.
 * Each tick adds a Q8.24 fixed-point step (in milliseconds) to an
 * accumulator. The step already includes the per-unit trim, so the
 * ISR cost is one 32-bit add, one shift and one mask.
 *
 * Trim convention (signed, ppm):
 *   trim_ppm = (true_elapsed / indicated_elapsed - 1) * 1e6
 * i.e. if the RC runs FAST, ticks are shorter than nominal, the clock
 * would gain, so trim_ppm is NEGATIVE. The step is computed exactly
 * (64-bit, round to nearest) as  step = 2^24 * tick_ms * (1e6 + trim)/1e6.
 * Resolution of the step is 2^-24 ms per tick (<0.1 ppm for 1 ms ticks).
 */
#ifndef TIMEKEEP_H
#define TIMEKEEP_H
#include <stdint.h>

#define TK_FRAC_BITS   24u
#define TK_FRAC_MASK   ((1ul << TK_FRAC_BITS) - 1ul)
#define TK_TRIM_LIMIT  150000L         /* +/-15 %: covers the +/-10 % factory
                                          * spread (Table 21-2); beyond this, refuse */
#define TK_TICK_MAX_MS 200u             /* keeps step < 2^32-2^24 and whole < 256 */

typedef struct {
    uint32_t step;      /* Q8.24 ms added per tick (includes trim)        */
    uint32_t frac;      /* fractional ms, always < 2^24                   */
    uint32_t ms;        /* whole corrected ms since tk_init (wraps ~49 d) */
    int32_t  trim_ppm;  /* applied trim                                   */
} tk_state_t;

/* Nominal tick period as a rational number of milliseconds, num/den.
 * 8 MHz RC, Timer0 CTC /64, OCR0A=124  -> 1 ms    (num=1,   den=1)
 * 32.768 kHz system clock, /1, 256     -> 7.8125 ms (num=125, den=16)
 * Tick must be <= TK_TICK_MAX_MS.
 * Returns 0 on success, -1 if trim or period is out of range (state then
 * uses trim 0). */
int tk_init(tk_state_t *s, uint32_t tick_num, uint32_t tick_den, int32_t trim_ppm);

/* Pure step computation, exposed for tests. 0 if out of range. */
uint32_t tk_step_for(uint32_t tick_num, uint32_t tick_den, int32_t trim_ppm);

/* Call from the timer ISR. Returns whole ms added this tick (0..230). */
static inline uint8_t tk_tick(tk_state_t *s)
{
    uint32_t a = s->frac + s->step;     /* frac<2^24, step<2^32-2^24: no wrap */
    uint8_t whole = (uint8_t)(a >> TK_FRAC_BITS);
    s->frac = a & TK_FRAC_MASK;
    s->ms += whole;
    return whole;
}

/* Display helpers (call with the ISR masked on AVR, see TK_ATOMIC). */
static inline uint32_t tk_ms(const tk_state_t *s) { return s->ms; }
static inline uint32_t tk_ds(const tk_state_t *s) { return s->ms / 100u; }

/* Remaining-time helpers for a player's clock, saturating at 0.
 * Display rounds UP so "0.0" is only shown once the flag has fallen. */
static inline uint32_t tk_sub_sat(uint32_t remaining_ms, uint32_t dt_ms)
{ return dt_ms >= remaining_ms ? 0u : remaining_ms - dt_ms; }
static inline uint32_t tk_remaining_ds_ceil(uint32_t remaining_ms)
{ return remaining_ms / 100u + (remaining_ms % 100u ? 1u : 0u); }

/* Interval between two tk_ms() readings, correct across the 2^32 wrap. */
static inline uint32_t tk_elapsed(uint32_t now, uint32_t then) { return now - then; }

/* ---- Trim record in EEPROM (7 bytes) ---------------------------------
 * [0]='C' [1]='T' [2..5]=int32 trim_ppm little-endian [6]=crc8 (poly 0x07)
 * Blank EEPROM (0xFF) or bad CRC -> trim 0 and tk_trim_load returns -1,
 * so firmware can flag "uncalibrated" (e.g. one LED blink at power-up). */
#define TK_EE_LEN 7u
uint8_t tk_crc8(const uint8_t *p, uint8_t n);
void    tk_trim_pack(int32_t trim_ppm, uint8_t out[TK_EE_LEN]);
int     tk_trim_unpack(const uint8_t in[TK_EE_LEN], int32_t *trim_ppm);

#endif
