#include "test.h"
#include <stdbool.h>
#include <stdint.h>

int64_t seconds_in_years(int32_t years);
uint64_t mul_u32(uint32_t a, uint32_t b);
bool less_than(int32_t a, uint32_t b);
uint32_t avg_u32(uint32_t a, uint32_t b);
size_t last_index_of(const int32_t *v, size_t n, int32_t x);

static void t_years(void)
{
    CHECK_INT(seconds_in_years(1), 31536000);
    CHECK_INT(seconds_in_years(0), 0);
}
static void t_less(void)
{
    CHECK(less_than(3, 5));
    CHECK(!less_than(5, 5));
    CHECK_MSG(less_than(-1, 0), "-1 < 0 is true");
}
static void t_last(void)
{
    static const int32_t v[] = {7, 3, 7};
    CHECK_INT(last_index_of(v, 3, 7), 2);
    CHECK_INT(last_index_of(v, 3, 3), 1);
}
static void t_years_big(void)
{
    CHECK_INT(seconds_in_years(68), 2144448000);
    CHECK_INT(seconds_in_years(69), 2175984000LL);
    CHECK_INT(seconds_in_years(100), 3153600000LL);
    CHECK_INT(seconds_in_years(10000), 315360000000LL);
}
static void t_mul(void)
{
    CHECK_UINT(mul_u32(4000000000u, 2), 8000000000ULL);
    CHECK_UINT(mul_u32(65536, 65536), 4294967296ULL);
    CHECK_UINT(mul_u32(0xffffffffu, 0xffffffffu), 0xfffffffe00000001ULL);
    CHECK_UINT(mul_u32(123456, 0), 0);
    CHECK_UINT(mul_u32(70000, 70000), 4900000000ULL);
}
static void t_less_negative(void)
{
    CHECK(less_than(-1, 0xffffffffu));
    CHECK(less_than(INT32_MIN, 0));
    CHECK(less_than(-5, 3));
    CHECK(less_than(INT32_MIN, 0x80000000u));
}
static void t_less_large(void)
{
    CHECK(less_than(INT32_MAX, 0x80000000u));
    CHECK(!less_than(INT32_MAX, 0x7fffffffu));
    CHECK(!less_than(0, 0));
    CHECK(less_than(0, 1));
    CHECK(!less_than(1, 0));
}
static void t_avg_small(void)
{
    CHECK_UINT(avg_u32(1, 2), 1);
    CHECK_UINT(avg_u32(2, 4), 3);
    CHECK_UINT(avg_u32(0, 0), 0);
    CHECK_UINT(avg_u32(7, 0), 3);
}
static void t_avg_big(void)
{
    CHECK_UINT(avg_u32(4000000000u, 4000000002u), 4000000001u);
    CHECK_UINT(avg_u32(0xffffffffu, 0xffffffffu), 0xffffffffu);
    CHECK_UINT(avg_u32(0xffffffffu, 0xfffffffeu), 0xfffffffeu);
    CHECK_UINT(avg_u32(0, 0xffffffffu), 0x7fffffffu);
    CHECK_UINT(avg_u32(0x80000000u, 0x80000000u), 0x80000000u);
}
static void t_last_absent(void)
{
    static const int32_t v[] = {1, 2, 3, 4};
    CHECK_INT(last_index_of(v, 4, 9), 4);
    CHECK_INT(last_index_of(v, 3, 4), 3);
}
static void t_last_empty(void)
{
    CHECK_INT(last_index_of(NULL, 0, 5), 0);
}
static void t_last_first(void)
{
    static const int32_t v[] = {-1, 0, 0, 0};
    CHECK_INT(last_index_of(v, 4, -1), 0);
    CHECK_INT(last_index_of(v, 1, -1), 0);
    CHECK_INT(last_index_of(v, 4, 0), 3);
}

TESTS {
    VISIBLE("seconds_in_years small", t_years),
    VISIBLE("less_than small", t_less),
    VISIBLE("last_index_of found", t_last),
    HIDDEN("seconds_in_years beyond 68 years", t_years_big),
    HIDDEN("mul_u32 beyond 32 bits", t_mul),
    HIDDEN("less_than with negative a", t_less_negative),
    HIDDEN("less_than near 2^31", t_less_large),
    HIDDEN("avg_u32 small values", t_avg_small),
    HIDDEN("avg_u32 near UINT32_MAX", t_avg_big),
    HIDDEN("last_index_of not found", t_last_absent),
    HIDDEN("last_index_of with n == 0", t_last_empty),
    HIDDEN("last_index_of at index 0", t_last_first),
} END_TESTS
