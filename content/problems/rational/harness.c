#include "test.h"
#include "problem.h"

static struct frac F(int n, int d)
{
    struct frac f;
    f.num = n;
    f.den = d;
    return f;
}

#define CHECK_FRAC(expr, n, d)                                                                 \
    do {                                                                                       \
        struct frac got_ = (expr);                                                             \
        CHECK_MSG(got_.num == (n) && got_.den == (d), "%s: got %d/%d, want %d/%d", #expr,      \
                  got_.num, got_.den, (n), (d));                                               \
    } while (0)

static void t_make(void)
{
    CHECK_FRAC(frac_make(2, 4), 1, 2);
    CHECK_FRAC(frac_make(3, -6), -1, 2);
    CHECK_FRAC(frac_make(0, -5), 0, 1);
}
static void t_add(void)
{
    CHECK_FRAC(frac_add(F(1, 2), F(1, 3)), 5, 6);
    CHECK_FRAC(frac_add(F(1, 2), F(-1, 2)), 0, 1);
}
static void t_cmp(void)
{
    CHECK_INT(frac_cmp(F(1, 3), F(1, 2)), -1);
    CHECK_INT(frac_cmp(F(1, 2), F(1, 2)), 0);
    CHECK_INT(frac_cmp(F(-1, 2), F(-2, 3)), 1);
}
static void t_make_signs(void)
{
    CHECK_FRAC(frac_make(-4, -8), 1, 2);
    CHECK_FRAC(frac_make(-4, 8), -1, 2);
    CHECK_FRAC(frac_make(7, 1), 7, 1);
    CHECK_FRAC(frac_make(-7, -1), 7, 1);
    CHECK_FRAC(frac_make(0, 1000000), 0, 1);
    CHECK_FRAC(frac_make(1000000, -1000000), -1, 1);
}
static void t_reduce(void)
{
    struct frac f = F(10, -4);
    frac_reduce(&f);
    CHECK_FRAC(f, -5, 2);
    f = F(0, -3);
    frac_reduce(&f);
    CHECK_FRAC(f, 0, 1);
    f = F(999999, 333333);
    frac_reduce(&f);
    CHECK_FRAC(f, 3, 1);
}
static void t_add_reduces(void)
{
    CHECK_FRAC(frac_add(F(1, 2), F(1, 2)), 1, 1);
    CHECK_FRAC(frac_add(F(1, 6), F(1, 3)), 1, 2);
    CHECK_FRAC(frac_add(F(-1, 4), F(-1, 4)), -1, 2);
    CHECK_FRAC(frac_add(F(0, 1), F(-3, 7)), -3, 7);
}
static void t_add_big(void)
{
    /* the cross products are about 10^12 */
    CHECK_FRAC(frac_add(F(999999, 1000000), F(1, 1000000)), 1, 1);
    CHECK_FRAC(frac_add(F(1000, 999999), F(1, 3)), 334333, 999999);
}
static void t_mul(void)
{
    CHECK_FRAC(frac_mul(F(2, 3), F(3, 4)), 1, 2);
    CHECK_FRAC(frac_mul(F(-2, 3), F(3, 2)), -1, 1);
    CHECK_FRAC(frac_mul(F(-2, 3), F(-3, 5)), 2, 5);
    CHECK_FRAC(frac_mul(F(0, 1), F(-5, 7)), 0, 1);
    CHECK_FRAC(frac_mul(F(1000000, 999999), F(999999, 1000000)), 1, 1);
}
static void t_cmp_big(void)
{
    CHECK_INT(frac_cmp(F(999999, 1000000), F(999998, 999999)), 1);
    CHECK_INT(frac_cmp(F(999998, 999999), F(999999, 1000000)), -1);
    CHECK_INT(frac_cmp(F(-999999, 1000000), F(-999998, 999999)), -1);
}
static void t_cmp_signs(void)
{
    CHECK_INT(frac_cmp(F(-1, 1000000), F(0, 1)), -1);
    CHECK_INT(frac_cmp(F(0, 1), F(0, 1)), 0);
    CHECK_INT(frac_cmp(F(1, 1000000), F(-1000000, 1)), 1);
}
static void t_value_semantics(void)
{
    struct frac a = F(1, 2), b = F(1, 3), s;
    s = frac_add(a, b);
    CHECK_MSG(a.num == 1 && a.den == 2 && b.num == 1 && b.den == 3, "arguments must not change");
    CHECK_FRAC(s, 5, 6);
    s = frac_mul(s, s);
    CHECK_FRAC(s, 25, 36);
}

TESTS {
    VISIBLE("frac_make", t_make),
    VISIBLE("frac_add", t_add),
    VISIBLE("frac_cmp", t_cmp),
    HIDDEN("signs in frac_make", t_make_signs),
    HIDDEN("frac_reduce through a pointer", t_reduce),
    HIDDEN("sums that reduce", t_add_reduces),
    HIDDEN("sums with products near 10^12", t_add_big),
    HIDDEN("frac_mul", t_mul),
    HIDDEN("compare fractions near 1", t_cmp_big),
    HIDDEN("compare across zero", t_cmp_signs),
    HIDDEN("structs are passed by value", t_value_semantics),
} END_TESTS
