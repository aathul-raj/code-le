/* Plausible bugs: the textbook bit-smear with no special case, so
   round_up_pow2(0) wraps to 0; and align_up uses (addr + align - 1) & mask,
   which silently wraps near UINTPTR_MAX instead of reporting failure. */
#include <stdbool.h>
#include <stdint.h>

bool is_pow2(uint32_t x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

uint32_t round_up_pow2(uint32_t x)
{
    x--;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return x + 1;
}

bool align_up(uintptr_t addr, uintptr_t align, uintptr_t *out)
{
    if (align == 0 || (align & (align - 1)) != 0)
        return false;
    *out = (addr + align - 1) & ~(align - 1);
    return true;
}
