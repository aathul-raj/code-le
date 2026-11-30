#include <stdint.h>

/* Digit-by-digit (binary "long division") square root. root accumulates the
   answer shifted so that each candidate bit can be tried with one compare:
   at every step we ask whether (2*root + bit) * bit still fits in rem. */
uint32_t isqrt64(uint64_t n)
{
    uint64_t rem = n, root = 0;
    uint64_t bit = (uint64_t)1 << 62;    /* highest power of four in 64 bits */

    while (bit > n)
        bit >>= 2;
    while (bit) {
        if (rem >= root + bit) {
            rem -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return (uint32_t)root;
}
