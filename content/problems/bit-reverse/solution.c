#include <stdint.h>

/* Divide and conquer: swap adjacent bits, then adjacent pairs, nibbles,
   bytes and finally the two halves. After the five swaps every bit has
   moved from position i to 31 - i. */
uint32_t reverse_bits(uint32_t x)
{
    x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1);
    x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);
    x = ((x >> 4) & 0x0f0f0f0fu) | ((x & 0x0f0f0f0fu) << 4);
    x = ((x >> 8) & 0x00ff00ffu) | ((x & 0x00ff00ffu) << 8);
    return (x >> 16) | (x << 16);
}

/* Binary search for the lowest set bit: if the low half is all zero, the
   answer is at least 16, so add 16 and look at the high half; repeat with
   8, 4, 2, 1. Zero is handled up front. */
int ctz32(uint32_t x)
{
    int n = 0;

    if (x == 0)
        return 32;
    if ((x & 0xffffu) == 0) { n += 16; x >>= 16; }
    if ((x & 0xffu) == 0)   { n += 8;  x >>= 8; }
    if ((x & 0xfu) == 0)    { n += 4;  x >>= 4; }
    if ((x & 0x3u) == 0)    { n += 2;  x >>= 2; }
    if ((x & 0x1u) == 0)    { n += 1; }
    return n;
}
