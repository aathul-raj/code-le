/* Plausible bug: morton_add masks each coordinate out and adds, but leaves
   the other coordinate's bit positions as zeros, so a carry from one x bit
   lands in a y position and is masked away instead of reaching the next x
   bit. Encode and decode are correct. */
#include <stdint.h>

static uint32_t spread(uint32_t v)
{
    v &= 0x0000ffffu;
    v = (v | (v << 8)) & 0x00ff00ffu;
    v = (v | (v << 4)) & 0x0f0f0f0fu;
    v = (v | (v << 2)) & 0x33333333u;
    v = (v | (v << 1)) & 0x55555555u;
    return v;
}

static uint32_t compact(uint32_t v)
{
    v &= 0x55555555u;
    v = (v | (v >> 1)) & 0x33333333u;
    v = (v | (v >> 2)) & 0x0f0f0f0fu;
    v = (v | (v >> 4)) & 0x00ff00ffu;
    v = (v | (v >> 8)) & 0x0000ffffu;
    return v;
}

uint32_t morton_encode(uint16_t x, uint16_t y)
{
    return spread(x) | (spread(y) << 1);
}

void morton_decode(uint32_t z, uint16_t *x, uint16_t *y)
{
    *x = (uint16_t)compact(z);
    *y = (uint16_t)compact(z >> 1);
}

uint32_t morton_add(uint32_t a, uint32_t b)
{
    uint32_t xs = ((a & 0x55555555u) + (b & 0x55555555u)) & 0x55555555u;
    uint32_t ys = ((a & 0xaaaaaaaau) + (b & 0xaaaaaaaau)) & 0xaaaaaaaau;
    return xs | ys;
}
