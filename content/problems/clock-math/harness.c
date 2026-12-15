#include "test.h"
#include <limits.h>

int floor_div(int a, int b);
int floor_mod(int a, int b);
int clock_add(int hour, int delta);

/* Reference, written differently from the obvious solution. */
static int ref_div(int a, int b)
{
    long long q = (long long)a / b, r = (long long)a % b;
    if (r != 0 && ((r < 0) != (b < 0))) q--;
    return (int)q;
}

static void t_examples_div(void)
{
    CHECK_INT(floor_div(7, 2), 3);
    CHECK_INT(floor_div(-7, 2), -4);
    CHECK_INT(floor_div(-6, 3), -2);
}
static void t_examples_mod(void)
{
    CHECK_INT(floor_mod(7, 2), 1);
    CHECK_INT(floor_mod(-7, 2), 1);
    CHECK_INT(floor_mod(-6, 3), 0);
}
static void t_examples_clock(void)
{
    CHECK_INT(clock_add(22, 5), 3);
    CHECK_INT(clock_add(2, -5), 21);
    CHECK_INT(clock_add(0, 0), 0);
}
static void t_neg_divisor(void)
{
    CHECK_INT(floor_div(7, -2), -4);
    CHECK_INT(floor_mod(7, -2), -1);
    CHECK_INT(floor_div(1, -3), -1);
    CHECK_INT(floor_mod(1, -3), -2);
}
static void t_both_neg(void)
{
    CHECK_INT(floor_div(-7, -2), 3);
    CHECK_INT(floor_mod(-7, -2), -1);
    CHECK_INT(floor_div(-8, -2), 4);
    CHECK_INT(floor_mod(-8, -2), 0);
}
static void t_exact(void)
{
    CHECK_INT(floor_div(-9, 3), -3);
    CHECK_INT(floor_mod(-9, 3), 0);
    CHECK_INT(floor_div(9, -3), -3);
    CHECK_INT(floor_mod(9, -3), 0);
}
static void t_zero(void)
{
    CHECK_INT(floor_div(0, 5), 0);
    CHECK_INT(floor_mod(0, 5), 0);
    CHECK_INT(floor_div(0, -5), 0);
    CHECK_INT(floor_mod(0, -5), 0);
}
static void t_small_over_big(void)
{
    CHECK_INT(floor_div(-1, 1000), -1);
    CHECK_INT(floor_mod(-1, 1000), 999);
    CHECK_INT(floor_div(1, 1000), 0);
    CHECK_INT(floor_mod(1, 1000), 1);
}
static void t_extremes(void)
{
    CHECK_INT(floor_div(INT_MIN, 1), INT_MIN);
    CHECK_INT(floor_div(INT_MIN, 2), INT_MIN / 2);
    CHECK_INT(floor_mod(INT_MIN, 7), 5);
    CHECK_INT(floor_div(INT_MAX, -1), -INT_MAX);
    CHECK_INT(floor_mod(INT_MAX, -2), -1);
    CHECK_INT(floor_div(INT_MIN, INT_MAX), -2);
}
static void t_sweep(void)
{
    int a, b;
    for (a = -50; a <= 50; a++)
        for (b = -9; b <= 9; b++) {
            if (b == 0) continue;
            CHECK_MSG(floor_div(a, b) == ref_div(a, b), "floor_div(%d, %d): got %d, want %d", a, b,
                      floor_div(a, b), ref_div(a, b));
            CHECK_MSG(floor_mod(a, b) == a - b * ref_div(a, b), "floor_mod(%d, %d): got %d, want %d", a, b,
                      floor_mod(a, b), a - b * ref_div(a, b));
        }
}
static void t_clock_back(void)
{
    CHECK_INT(clock_add(0, -1), 23);
    CHECK_INT(clock_add(5, -24), 5);
    CHECK_INT(clock_add(5, -29), 0);
    CHECK_INT(clock_add(0, -48), 0);
}
static void t_clock_big(void)
{
    CHECK_INT(clock_add(23, 1000000000), 15);
    CHECK_INT(clock_add(0, -1000000000), 8);
    CHECK_INT(clock_add(12, 24 * 1000), 12);
}

TESTS {
    VISIBLE("floor_div examples", t_examples_div),
    VISIBLE("floor_mod examples", t_examples_mod),
    VISIBLE("clock_add examples", t_examples_clock),
    HIDDEN("negative divisor", t_neg_divisor),
    HIDDEN("both negative", t_both_neg),
    HIDDEN("exact negative multiples", t_exact),
    HIDDEN("zero dividend", t_zero),
    HIDDEN("small over large", t_small_over_big),
    HIDDEN("INT_MIN and INT_MAX", t_extremes),
    HIDDEN("every sign combination", t_sweep),
    HIDDEN("clock going backwards", t_clock_back),
    HIDDEN("clock with huge deltas", t_clock_big),
} END_TESTS
