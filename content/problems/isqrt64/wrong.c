/* The obvious answer, and the bug this problem is about: n is rounded to the
   nearest double (53-bit precision) before the square root, so just below a
   large perfect square the result comes out one too high; and for n near
   UINT64_MAX it rounds up to 2^64, whose square root 2^32 doesn't even fit. */
#include <math.h>
#include <stdint.h>

uint32_t isqrt64(uint64_t n)
{
    return (uint32_t)sqrt((double)n);
}
