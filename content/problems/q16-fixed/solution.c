#include <stdint.h>

typedef int32_t q16_t;

/* Applies the sign to a rounded magnitude and clamps to the int32 range.
   The negative limit is one larger in magnitude than the positive one. */
static q16_t finish(int neg, uint64_t mag)
{
    if (neg) {
        if (mag >= (uint64_t)1 << 31)
            return INT32_MIN;
        return (q16_t)-(int64_t)mag;
    }
    if (mag > (uint64_t)INT32_MAX)
        return INT32_MAX;
    return (q16_t)mag;
}

static uint64_t mag32(q16_t x)
{
    return x < 0 ? (uint64_t)0 - (uint64_t)(int64_t)x : (uint64_t)x;
}

/* Rounding happens on the magnitude, so ties go away from zero on both
   sides; shifting a negative product would round ties towards +infinity. */
q16_t q16_mul(q16_t a, q16_t b)
{
    uint64_t p = mag32(a) * mag32(b);        /* <= 2^62, cannot overflow */
    return finish((a < 0) != (b < 0), (p + 0x8000) >> 16);
}

q16_t q16_div(q16_t a, q16_t b)
{
    uint64_t num, den;

    if (b == 0)
        return a > 0 ? INT32_MAX : a < 0 ? INT32_MIN : 0;
    num = mag32(a) << 16;                    /* <= 2^47 */
    den = mag32(b);
    /* round(num / den), ties up: floor((2*num + den) / (2*den)) */
    return finish((a < 0) != (b < 0), (2 * num + den) / (2 * den));
}
