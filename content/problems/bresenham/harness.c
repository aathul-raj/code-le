#include <stdlib.h>
#include "test.h"
#include "problem.h"

#define MAXPTS 2000002
#define GUARD 4
#define CANARY 0x5a5a5a5a
/* Heap, not static: large static arrays make the wasm build slow. */
static struct point *area, *out;

static void reset(size_t cap)
{
    size_t i;
    if (!area) {
        area = malloc((MAXPTS + 2 * GUARD) * sizeof *area);
        out = area + GUARD;
    }
    for (i = 0; i < cap + 2 * GUARD; i++) area[i].x = area[i].y = CANARY;
}
static int guards_ok(size_t cap)
{
    size_t i;
    for (i = 0; i < GUARD; i++) {
        if (area[i].x != CANARY || area[i].y != CANARY) return 0;
        if (out[cap + i].x != CANARY || out[cap + i].y != CANARY) return 0;
    }
    return 1;
}

/* Reference straight from the definition in DESCRIPTION, in 64-bit math:
   returns the number of points and stores point k in *p. */
static size_t ref(int x0, int y0, int x1, int y1, int64_t k, struct point *p)
{
    int64_t adx = llabs((int64_t)x1 - x0), ady = llabs((int64_t)y1 - y0);
    int sx = x1 < x0 ? -1 : 1, sy = y1 < y0 ? -1 : 1;
    if (adx >= ady) {
        int64_t off = adx ? (2 * k * ady + adx) / (2 * adx) : 0;
        p->x = (int)(x0 + sx * k);
        p->y = (int)(y0 + sy * off);
        return (size_t)adx + 1;
    } else {
        int64_t off = (2 * k * adx + ady) / (2 * ady);
        p->x = (int)(x0 + sx * off);
        p->y = (int)(y0 + sy * k);
        return (size_t)ady + 1;
    }
}

/* Lets tests pass a cap without the compiler folding it into a constant. */
static size_t cap_of(size_t c) { return c; }

#define EXPECT_LINE(x0, y0, x1, y1, cap_)                                        \
    do {                                                                          \
        struct point w_;                                                          \
        size_t cap = cap_of(cap_), n_ = ref(x0, y0, x1, y1, 0, &w_), got_, i_;    \
        reset(cap);                                                               \
        got_ = bresenham(x0, y0, x1, y1, out, cap);                               \
        CHECK_MSG(guards_ok(cap), "(%d,%d)->(%d,%d): wrote outside out[0..cap-1] (cap=%zu)", \
                  x0, y0, x1, y1, cap);                                           \
        CHECK_MSG(got_ == n_, "(%d,%d)->(%d,%d): returned %zu, want %zu",        \
                  x0, y0, x1, y1, got_, n_);                                      \
        for (i_ = 0; i_ < n_ && i_ < cap; i_++) {                                 \
            ref(x0, y0, x1, y1, (int64_t)i_, &w_);                                \
            CHECK_MSG(out[i_].x == w_.x && out[i_].y == w_.y,                     \
                      "(%d,%d)->(%d,%d): point %zu is (%d,%d), want (%d,%d)",      \
                      x0, y0, x1, y1, i_, out[i_].x, out[i_].y, w_.x, w_.y);      \
        }                                                                         \
    } while (0)

/* Literal expectations for the statement examples. */
#define EXPECT_PTS(x0, y0, x1, y1, ...)                                          \
    do {                                                                          \
        static const struct point lit_[] = {__VA_ARGS__};                        \
        size_t nl_ = sizeof lit_ / sizeof lit_[0], i_, got_;                     \
        reset(16);                                                                \
        got_ = bresenham(x0, y0, x1, y1, out, 16);                                \
        CHECK_MSG(guards_ok(16), "wrote outside out[0..cap-1]");                 \
        CHECK_MSG(got_ == nl_, "returned %zu, want %zu", got_, nl_);              \
        for (i_ = 0; i_ < nl_; i_++)                                              \
            CHECK_MSG(out[i_].x == lit_[i_].x && out[i_].y == lit_[i_].y,         \
                      "point %zu is (%d,%d), want (%d,%d)", i_, out[i_].x,         \
                      out[i_].y, lit_[i_].x, lit_[i_].y);                         \
    } while (0)

static void t_shallow(void)
{
    (void)codele_quote;
    EXPECT_PTS(0, 0, 5, 2, {0, 0}, {1, 0}, {2, 1}, {3, 1}, {4, 2}, {5, 2});
}
static void t_tie(void)
{
    EXPECT_PTS(0, 0, 4, 1, {0, 0}, {1, 0}, {2, 1}, {3, 1}, {4, 1});
}
static void t_tie_reversed(void)
{
    EXPECT_PTS(4, 1, 0, 0, {4, 1}, {3, 1}, {2, 0}, {1, 0}, {0, 0});
}
static void t_steep(void)
{
    EXPECT_PTS(1, 1, -1, -4, {1, 1}, {1, 0}, {0, -1}, {0, -2}, {-1, -3}, {-1, -4});
}
static void t_point(void)       { EXPECT_PTS(7, -3, 7, -3, {7, -3}); }
static void t_axis(void)
{
    EXPECT_LINE(0, 0, 6, 0, 16);
    EXPECT_LINE(0, 0, -6, 0, 16);
    EXPECT_LINE(2, 9, 2, 1, 16);
    EXPECT_LINE(2, -9, 2, 1, 16);
}
static void t_diagonals(void)
{
    EXPECT_LINE(0, 0, 5, 5, 16);
    EXPECT_LINE(0, 0, -5, 5, 16);
    EXPECT_LINE(0, 0, 5, -5, 16);
    EXPECT_LINE(3, 3, -2, -2, 16);
}
static void t_octants(void)
{
    /* One line with an exact tie in each of the eight octants. */
    EXPECT_LINE(0, 0, 6, 1, 16);
    EXPECT_LINE(0, 0, 1, 6, 16);
    EXPECT_LINE(0, 0, -1, 6, 16);
    EXPECT_LINE(0, 0, -6, 1, 16);
    EXPECT_LINE(0, 0, -6, -1, 16);
    EXPECT_LINE(0, 0, -1, -6, 16);
    EXPECT_LINE(0, 0, 1, -6, 16);
    EXPECT_LINE(0, 0, 6, -1, 16);
}
static uint32_t rng = 31337;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static void t_random(void)
{
    int t;
    for (t = 0; t < 3000; t++) {
        int x0 = (int)(rnd() % 61) - 30, y0 = (int)(rnd() % 61) - 30;
        int x1 = (int)(rnd() % 61) - 30, y1 = (int)(rnd() % 61) - 30;
        EXPECT_LINE(x0, y0, x1, y1, 128);
    }
}
static void t_cap_small(void)
{
    EXPECT_LINE(0, 0, 10, 3, 4);
    EXPECT_LINE(0, 0, -3, 10, 1);
    EXPECT_LINE(0, 0, 10, 3, 11);
}
static void t_cap_zero(void)
{
    CHECK_INT(bresenham(0, 0, 9, 4, NULL, 0), 10);
    EXPECT_LINE(-5, -5, 5, 4, 0);
}
static void t_long(void)
{
    /* Full width of the allowed range: 2000001 points. */
    EXPECT_LINE(-1000000, -999999, 1000000, 333333, MAXPTS);
    EXPECT_LINE(999999, 1000000, -1000000, -1000000, MAXPTS);
}
static void t_long_capped(void)
{
    EXPECT_LINE(1000000, -1000000, -1000000, 1000000, 10);
}

TESTS {
    VISIBLE("shallow line (0,0)->(5,2)", t_shallow),
    VISIBLE("exact tie (0,0)->(4,1)", t_tie),
    VISIBLE("steep line in the third quadrant", t_steep),
    VISIBLE("the tie line reversed", t_tie_reversed),
    HIDDEN("single point", t_point),
    HIDDEN("horizontal and vertical", t_axis),
    HIDDEN("45-degree diagonals", t_diagonals),
    HIDDEN("a tie in every octant", t_octants),
    HIDDEN("3000 random short lines", t_random),
    HIDDEN("cap smaller than the line", t_cap_small),
    HIDDEN("cap 0 with NULL out", t_cap_zero),
    HIDDEN("2000001-point lines across the full coordinate range", t_long),
    HIDDEN("long diagonal with tiny cap", t_long_capped),
} END_TESTS
