#include <stdbool.h>
#include <stdint.h>

/* x & (x - 1) clears the lowest set bit; only powers of two become 0. */
bool is_pow2(uint32_t x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

/* Smear the highest set bit of x - 1 into every lower position, then add 1.
   x == 0 would turn x - 1 into all ones and wrap to 0, so handle it first;
   anything above 2^31 smears to all ones and wraps to 0, as specified. */
uint32_t round_up_pow2(uint32_t x)
{
    if (x == 0)
        return 1;
    x--;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return x + 1;
}

/* Padding to the next multiple is (0 - addr) & (align - 1), which never
   overflows; the only overflow is adding it, so compare against the room
   left below UINTPTR_MAX first. */
bool align_up(uintptr_t addr, uintptr_t align, uintptr_t *out)
{
    uintptr_t pad;

    if (align == 0 || (align & (align - 1)) != 0)
        return false;
    pad = (0 - addr) & (align - 1);
    if (pad > UINTPTR_MAX - addr)
        return false;
    *out = addr + pad;
    return true;
}
