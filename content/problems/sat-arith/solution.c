#include <stdint.h>

/* code-le's compiler defines INT64_MIN as an unsigned constant, so spell the
   value in a way that is a signed int64_t everywhere. */
#define I64_MIN (-INT64_MAX - 1)

/* Each check is arranged so the expression it evaluates cannot overflow:
   INT64_MAX - b is safe when b > 0, I64_MIN - b is safe when b < 0. */
int64_t sat_add64(int64_t a, int64_t b)
{
    if (b > 0 && a > INT64_MAX - b)
        return INT64_MAX;
    if (b < 0 && a < I64_MIN - b)
        return I64_MIN;
    return a + b;
}

/* Not sat_add64(a, -b): -INT64_MIN overflows. */
int64_t sat_sub64(int64_t a, int64_t b)
{
    if (b < 0 && a > INT64_MAX + b)
        return INT64_MAX;
    if (b > 0 && a < I64_MIN + b)
        return I64_MIN;
    return a - b;
}

/* Multiply magnitudes in uint64_t. The negative limit is 2^63, one more than
   the positive limit, so INT64_MIN * 1 fits but INT64_MIN * -1 does not. */
int64_t sat_mul64(int64_t a, int64_t b)
{
    uint64_t ua = a < 0 ? (uint64_t)0 - (uint64_t)a : (uint64_t)a;
    uint64_t ub = b < 0 ? (uint64_t)0 - (uint64_t)b : (uint64_t)b;
    int neg = (a < 0) != (b < 0);
    uint64_t limit = neg ? (uint64_t)1 << 63 : (uint64_t)INT64_MAX;
    uint64_t p;

    if (ua == 0 || ub == 0)
        return 0;
    if (ua > limit / ub)
        return neg ? I64_MIN : INT64_MAX;
    p = ua * ub;                                   /* <= limit */
    if (!neg)
        return (int64_t)p;
    return p == (uint64_t)1 << 63 ? I64_MIN : -(int64_t)p;
}
