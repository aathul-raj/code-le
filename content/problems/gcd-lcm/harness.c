#include "test.h"
#include <limits.h>

int gcd(int a, int b);
int lcm(int a, int b);

static void t_gcd_examples(void)
{
    CHECK_INT(gcd(12, 18), 6);
    CHECK_INT(gcd(-12, 18), 6);
    CHECK_INT(gcd(7, 0), 7);
}
static void t_lcm_examples(void)
{
    CHECK_INT(lcm(4, 6), 12);
    CHECK_INT(lcm(-4, 6), 12);
    CHECK_INT(lcm(0, 5), 0);
}
static void t_zeros(void)
{
    CHECK_INT(gcd(0, 0), 0);
    CHECK_INT(gcd(0, 9), 9);
    CHECK_INT(gcd(0, -9), 9);
    CHECK_INT(gcd(-9, 0), 9);
    CHECK_INT(lcm(0, 0), 0);
    CHECK_INT(lcm(7, 0), 0);
}
static void t_signs(void)
{
    CHECK_INT(gcd(12, -18), 6);
    CHECK_INT(gcd(-12, -18), 6);
    CHECK_INT(lcm(4, -6), 12);
    CHECK_INT(lcm(-4, -6), 12);
}
static void t_coprime(void)
{
    CHECK_INT(gcd(17, 5), 1);
    CHECK_INT(gcd(1, 1000000), 1);
    CHECK_INT(lcm(7, 9), 63);
}
static void t_same(void)
{
    CHECK_INT(gcd(42, 42), 42);
    CHECK_INT(lcm(42, 42), 42);
    CHECK_INT(gcd(1, 1), 1);
}
static void t_fast(void)
{
    CHECK_INT(gcd(INT_MAX, 1), 1);
    CHECK_INT(gcd(1, INT_MAX), 1);
    CHECK_INT(gcd(INT_MAX, INT_MAX - 1), 1);
    CHECK_INT(gcd(-INT_MAX, 2), 1);
}
static void t_fibonacci(void)
{
    /* consecutive Fibonacci numbers: the slowest case for Euclid */
    CHECK_INT(gcd(1836311903, 1134903170), 1);
    CHECK_INT(gcd(1134903170, 1836311903), 1);
}
static void t_big_common(void)
{
    CHECK_INT(gcd(2000000000, 1500000000), 500000000);
    CHECK_INT(gcd(1073741824, 536870912), 536870912);
}
static void t_lcm_overflowing_product(void)
{
    CHECK_INT(lcm(65536, 65536), 65536);
    CHECK_INT(lcm(2000000000, 1000000000), 2000000000);
    CHECK_INT(lcm(46341, 46341 * 2), 92682);
    CHECK_INT(lcm(-46340, 46341), 2147441940);
}
static void t_lcm_sweep(void)
{
    int a, b;
    for (a = 1; a <= 40; a++)
        for (b = 1; b <= 40; b++) {
            int g = 1, k;
            for (k = 1; k <= a; k++)
                if (a % k == 0 && b % k == 0) g = k;
            CHECK_MSG(gcd(a, b) == g, "gcd(%d, %d): got %d, want %d", a, b, gcd(a, b), g);
            CHECK_MSG(lcm(a, b) == a / g * b, "lcm(%d, %d): got %d, want %d", a, b, lcm(a, b), a / g * b);
        }
}

TESTS {
    VISIBLE("gcd examples", t_gcd_examples),
    VISIBLE("lcm examples", t_lcm_examples),
    HIDDEN("zeros", t_zeros),
    HIDDEN("negative arguments", t_signs),
    HIDDEN("coprime pairs", t_coprime),
    HIDDEN("equal arguments", t_same),
    HIDDEN("one huge, one tiny (must be fast)", t_fast),
    HIDDEN("consecutive Fibonacci numbers", t_fibonacci),
    HIDDEN("large common factors", t_big_common),
    HIDDEN("lcm whose a * b overflows", t_lcm_overflowing_product),
    HIDDEN("every pair up to 40", t_lcm_sweep),
} END_TESTS
