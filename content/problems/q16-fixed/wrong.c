/* Plausible bug: rounds by adding half an ulp to the signed intermediate and
   then dividing/shifting. Positive results are right, but for negative
   results ties go the wrong way (towards +infinity, or towards zero after a
   truncating divide), and the saturation is otherwise correct. */
#include <stdint.h>

typedef int32_t q16_t;

static q16_t clamp(int64_t v)
{
    if (v > INT32_MAX) return INT32_MAX;
    if (v < INT32_MIN) return INT32_MIN;
    return (q16_t)v;
}

q16_t q16_mul(q16_t a, q16_t b)
{
    int64_t p = (int64_t)a * b;
    return clamp((p + 0x8000) / 65536);
}

q16_t q16_div(q16_t a, q16_t b)
{
    int64_t num;
    if (b == 0)
        return a > 0 ? INT32_MAX : a < 0 ? INT32_MIN : 0;
    num = (int64_t)a * 65536;
    return clamp((num + b / 2) / b);
}
