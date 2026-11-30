#include <stdint.h>

uint32_t to_gray(uint32_t n)
{
    return n ^ (n >> 1);
}

/* Prefix XOR from the top: after the shifts by 1, 2, 4, 8 and 16, bit i
   holds the XOR of bits i..31, which undoes n ^ (n >> 1). */
uint32_t from_gray(uint32_t g)
{
    g ^= g >> 1;
    g ^= g >> 2;
    g ^= g >> 4;
    g ^= g >> 8;
    g ^= g >> 16;
    return g;
}

/* Unsigned arithmetic wraps, so the last position + 1 is position 0. */
uint32_t gray_next(uint32_t g)
{
    return to_gray(from_gray(g) + 1);
}
