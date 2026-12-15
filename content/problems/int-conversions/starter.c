#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

int64_t seconds_in_years(int32_t years)
{
    return years * 365 * 24 * 60 * 60;
}

uint64_t mul_u32(uint32_t a, uint32_t b)
{
    return a * b;
}

bool less_than(int32_t a, uint32_t b)
{
    return a < b;
}

uint32_t avg_u32(uint32_t a, uint32_t b)
{
    return (a + b) / 2;
}

size_t last_index_of(const int32_t *v, size_t n, int32_t x)
{
    for (size_t i = n - 1; i >= 0; i--)
        if (v[i] == x)
            return i;
    return n;
}
