#include <stdint.h>

#define EVEN 0x55555555u   /* x bits */
#define ODD  0xaaaaaaaau   /* y bits */

/* Spread the low 16 bits of v so bit i lands on bit 2i. Each step moves the
   upper half of every group up by half the group width, then masks off the
   copies that landed in the wrong place. */
static uint32_t spread(uint32_t v)
{
    v &= 0x0000ffffu;
    v = (v | (v << 8)) & 0x00ff00ffu;
    v = (v | (v << 4)) & 0x0f0f0f0fu;
    v = (v | (v << 2)) & 0x33333333u;
    v = (v | (v << 1)) & 0x55555555u;
    return v;
}

/* The exact reverse: gather the even bits back into the low 16. */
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
    /* Widen before shifting: a uint16_t promotes to int, not to unsigned. */
    return spread(x) | (spread(y) << 1);
}

void morton_decode(uint32_t z, uint16_t *x, uint16_t *y)
{
    *x = (uint16_t)compact(z);
    *y = (uint16_t)compact(z >> 1);
}

/* Fill the other coordinate's bits of a with ones, so a carry out of any
   x bit ripples straight through the y gaps into the next x bit. Then mask
   back down. A carry out of bit 30 or 31 falls off the top of the word,
   which is exactly the per-coordinate wrap. */
uint32_t morton_add(uint32_t a, uint32_t b)
{
    uint32_t xs = ((a | ODD) + (b & EVEN)) & EVEN;
    uint32_t ys = ((a | EVEN) + (b & ODD)) & ODD;
    return xs | ys;
}
