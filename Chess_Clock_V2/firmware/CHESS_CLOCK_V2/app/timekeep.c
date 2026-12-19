/* timekeep.c - see timekeep.h */
#include "timekeep.h"

uint32_t tk_step_for(uint32_t tick_num, uint32_t tick_den, int32_t trim_ppm)
{
    if (tick_num == 0u || tick_den == 0u) return 0u;
    if (trim_ppm > TK_TRIM_LIMIT || trim_ppm < -TK_TRIM_LIMIT) return 0u;
    /* step = 2^24 * num * (1e6 + trim) / (den * 1e6), round to nearest.
     * num <= 200*den keeps the 64-bit numerator far from overflow. */
    if ((uint64_t)tick_num > (uint64_t)TK_TICK_MAX_MS * tick_den) return 0u;
    uint64_t n = ((uint64_t)tick_num << TK_FRAC_BITS) * (uint64_t)(1000000L + trim_ppm);
    uint64_t d = (uint64_t)tick_den * 1000000u;
    uint64_t q = (n + d / 2u) / d;
    if (q == 0u || q > (0xFFFFFFFFull - TK_FRAC_MASK)) return 0u;
    return (uint32_t)q;
}

int tk_init(tk_state_t *s, uint32_t tick_num, uint32_t tick_den, int32_t trim_ppm)
{
    int rc = 0;
    uint32_t st = tk_step_for(tick_num, tick_den, trim_ppm);
    if (st == 0u) { rc = -1; trim_ppm = 0; st = tk_step_for(tick_num, tick_den, 0); }
    s->step = st; s->frac = 0u; s->ms = 0u; s->trim_ppm = trim_ppm;
    return (st == 0u) ? -1 : rc;
}

uint8_t tk_crc8(const uint8_t *p, uint8_t n)
{
    uint8_t c = 0;
    while (n--) {
        c ^= *p++;
        for (uint8_t i = 0; i < 8; i++) c = (uint8_t)((c & 0x80) ? (c << 1) ^ 0x07 : (c << 1));
    }
    return c;
}

void tk_trim_pack(int32_t trim_ppm, uint8_t out[TK_EE_LEN])
{
    uint32_t u = (uint32_t)trim_ppm;
    out[0] = 'C'; out[1] = 'T';
    out[2] = (uint8_t)u; out[3] = (uint8_t)(u >> 8);
    out[4] = (uint8_t)(u >> 16); out[5] = (uint8_t)(u >> 24);
    out[6] = tk_crc8(out, 6);
}

int tk_trim_unpack(const uint8_t in[TK_EE_LEN], int32_t *trim_ppm)
{
    *trim_ppm = 0;
    if (in[0] != 'C' || in[1] != 'T' || tk_crc8(in, 6) != in[6]) return -1;
    uint32_t u = (uint32_t)in[2] | ((uint32_t)in[3] << 8) |
                 ((uint32_t)in[4] << 16) | ((uint32_t)in[5] << 24);
    int32_t t = (int32_t)u;
    if (t > TK_TRIM_LIMIT || t < -TK_TRIM_LIMIT) return -1;
    *trim_ppm = t;
    return 0;
}
