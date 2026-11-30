#include <stdint.h>

uint32_t morton_encode(uint16_t x, uint16_t y)
{
    /* your code here */
    return (uint32_t)x | ((uint32_t)y << 16);
}

void morton_decode(uint32_t z, uint16_t *x, uint16_t *y)
{
    *x = (uint16_t)z;
    *y = (uint16_t)(z >> 16);
}

uint32_t morton_add(uint32_t a, uint32_t b)
{
    return a + b;
}
