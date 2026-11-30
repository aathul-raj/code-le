/* Plausible bug: the prefix-XOR stops one doubling short (no >> 16), so bits
   in the low half never see the high half. Fine for small codes, wrong as
   soon as the top 16 bits are involved. */
#include <stdint.h>

uint32_t to_gray(uint32_t n)
{
    return n ^ (n >> 1);
}

uint32_t from_gray(uint32_t g)
{
    g ^= g >> 1;
    g ^= g >> 2;
    g ^= g >> 4;
    g ^= g >> 8;
    return g;
}

uint32_t gray_next(uint32_t g)
{
    return to_gray(from_gray(g) + 1);
}
