/* Plausible bug: the halving search for the lowest set bit forgets that
   zero has no set bit at all, so ctz32(0) falls through every step and
   returns 31 instead of 32. */
#include <stdint.h>

uint32_t reverse_bits(uint32_t x)
{
    uint32_t r = 0;
    int i;
    for (i = 0; i < 32; i++) {
        r = (r << 1) | (x & 1u);
        x >>= 1;
    }
    return r;
}

int ctz32(uint32_t x)
{
    int n = 0;
    if ((x & 0xffffu) == 0) { n += 16; x >>= 16; }
    if ((x & 0xffu) == 0)   { n += 8;  x >>= 8; }
    if ((x & 0xfu) == 0)    { n += 4;  x >>= 4; }
    if ((x & 0x3u) == 0)    { n += 2;  x >>= 2; }
    if ((x & 0x1u) == 0)    { n += 1; }
    return n;
}
