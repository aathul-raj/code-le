#include "test.h"
#include <limits.h>

void swap(int *a, int *b);
int divmod(int a, int b, int *q, int *r);
void minmax(const int *v, size_t n, int *min, int *max);

static void t_swap(void)
{
    int x = 1, y = 2;
    swap(&x, &y);
    CHECK_INT(x, 2);
    CHECK_INT(y, 1);
}
static void t_divmod(void)
{
    int q = 99, r = 99;
    CHECK_INT(divmod(-7, 2, &q, &r), 0);
    CHECK_INT(q, -4);
    CHECK_INT(r, 1);
    CHECK_INT(divmod(17, 5, &q, &r), 0);
    CHECK_INT(q, 3);
    CHECK_INT(r, 2);
}
static void t_minmax(void)
{
    int v[] = {4, -2, 9}, lo = 0, hi = 0;
    minmax(v, 3, &lo, &hi);
    CHECK_INT(lo, -2);
    CHECK_INT(hi, 9);
}
static void t_swap_same(void)
{
    int x = 5;
    swap(&x, &x);
    CHECK_MSG(x == 5, "swap(&x, &x) changed x to %d", x);
}
static void t_swap_array(void)
{
    int v[4] = {10, 20, 30, 40};
    swap(&v[0], &v[3]);
    swap(&v[1], &v[2]);
    CHECK(v[0] == 40 && v[1] == 30 && v[2] == 20 && v[3] == 10);
}
static void t_div_zero(void)
{
    int q = 11, r = 22;
    CHECK_INT(divmod(7, 0, &q, &r), -1);
    CHECK_MSG(q == 11 && r == 22, "outputs changed on failure: q=%d r=%d", q, r);
}
static void t_div_overflow(void)
{
    int q = 11, r = 22;
    CHECK_INT(divmod(INT_MIN, -1, &q, &r), -1);
    CHECK_MSG(q == 11 && r == 22, "outputs changed on failure: q=%d r=%d", q, r);
    CHECK_INT(divmod(INT_MIN, 1, &q, &r), 0);
    CHECK_INT(q, INT_MIN);
    CHECK_INT(r, 0);
}
static void t_div_null(void)
{
    int q = 0, r = 0;
    CHECK_INT(divmod(9, 4, NULL, &r), 0);
    CHECK_INT(r, 1);
    CHECK_INT(divmod(-9, 4, &q, NULL), 0);
    CHECK_INT(q, -3);
    CHECK_INT(divmod(9, 4, NULL, NULL), 0);
    CHECK_INT(divmod(9, 0, NULL, NULL), -1);
}
static void t_div_signs(void)
{
    int q, r, a, b;
    for (a = -20; a <= 20; a++)
        for (b = -6; b <= 6; b++) {
            long long wq;
            if (b == 0) continue;
            wq = a / b;
            if (a % b != 0 && ((a % b < 0) != (b < 0))) wq--;
            CHECK_INT(divmod(a, b, &q, &r), 0);
            CHECK_MSG(q == wq && r == a - b * wq, "divmod(%d, %d): q=%d r=%d, want q=%lld r=%lld", a, b, q, r,
                      wq, a - b * wq);
        }
}
static void t_minmax_positive(void)
{
    int v[] = {7, 3, 12, 5}, lo = 0, hi = 0;
    minmax(v, 4, &lo, &hi);
    CHECK_MSG(lo == 3, "min of {7, 3, 12, 5}: got %d, want 3", lo);
    CHECK_INT(hi, 12);
}
static void t_minmax_negative(void)
{
    int v[] = {-7, -3, -12, -5}, lo = 0, hi = 0;
    minmax(v, 4, &lo, &hi);
    CHECK_INT(lo, -12);
    CHECK_MSG(hi == -3, "max of {-7, -3, -12, -5}: got %d, want -3", hi);
}
static void t_minmax_edges(void)
{
    int one[] = {INT_MIN}, ext[] = {0, INT_MAX, INT_MIN, 1}, lo = 5, hi = 6;
    minmax(one, 1, &lo, &hi);
    CHECK(lo == INT_MIN && hi == INT_MIN);
    minmax(ext, 4, &lo, &hi);
    CHECK(lo == INT_MIN && hi == INT_MAX);
    lo = 5; hi = 6;
    minmax(NULL, 0, &lo, &hi);
    CHECK_MSG(lo == 5 && hi == 6, "n == 0 must store nothing");
}
static void t_minmax_null(void)
{
    int v[] = {3, 1, 2}, x = 0;
    minmax(v, 3, NULL, &x);
    CHECK_INT(x, 3);
    minmax(v, 3, &x, NULL);
    CHECK_INT(x, 1);
    minmax(v, 3, NULL, NULL);
}

TESTS {
    VISIBLE("swap", t_swap),
    VISIBLE("divmod", t_divmod),
    VISIBLE("minmax", t_minmax),
    HIDDEN("swap with itself", t_swap_same),
    HIDDEN("swap array elements", t_swap_array),
    HIDDEN("divide by zero leaves outputs alone", t_div_zero),
    HIDDEN("INT_MIN / -1", t_div_overflow),
    HIDDEN("NULL outputs", t_div_null),
    HIDDEN("every sign combination", t_div_signs),
    HIDDEN("all positive values", t_minmax_positive),
    HIDDEN("all negative values", t_minmax_negative),
    HIDDEN("one element, extremes, n == 0", t_minmax_edges),
    HIDDEN("minmax with NULL outputs", t_minmax_null),
} END_TESTS
