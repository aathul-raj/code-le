#include "test.h"
#include <limits.h>

size_t merge(const int a[], size_t na, const int b[], size_t nb, int out[]);
size_t unique(int a[], size_t n);

#define GUARD 0x5a5a5a5a
static int outbuf[600];

/* Merges into outbuf with guard values after na + nb, and checks the result. */
static int do_merge(const int *a, size_t na, const int *b, size_t nb, const int *want)
{
    size_t i, n = na + nb, got;
    for (i = 0; i < sizeof outbuf / sizeof outbuf[0]; i++) outbuf[i] = GUARD;
    got = merge(a, na, b, nb, outbuf);
    if (got != n) {
        codele_fail(__LINE__, "merge returned %zu, want %zu", got, n);
        return 0;
    }
    for (i = 0; i < n; i++)
        if (outbuf[i] != want[i]) {
            codele_fail(__LINE__, "out[%zu] = %d, want %d", i, outbuf[i], want[i]);
            return 0;
        }
    for (i = n; i < n + 8; i++)
        if (outbuf[i] != GUARD) {
            codele_fail(__LINE__, "wrote out[%zu], past the end of out (%zu elements)", i, n);
            return 0;
        }
    return 1;
}

static void t_example(void)
{
    static const int a[] = {1, 4, 9}, b[] = {2, 4, 5, 10}, w[] = {1, 2, 4, 4, 5, 9, 10};
    do_merge(a, 3, b, 4, w);
}
static void t_unique_example(void)
{
    int a[] = {1, 1, 2, 3, 3, 3, 7};
    static const int w[] = {1, 2, 3, 7};
    size_t k = unique(a, 7), i;
    CHECK_INT(k, 4);
    for (i = 0; i < 4; i++) CHECK_INT(a[i], w[i]);
}
static void t_both_empty(void)
{
    static const int a[] = {5}, b[] = {6};
    do_merge(a, 0, b, 0, a);
}
static void t_one_empty(void)
{
    static const int a[] = {1, 2, 3}, b[] = {7};
    if (!do_merge(a, 3, b, 0, a)) return;
    do_merge(b, 0, a, 3, a);
}
static void t_b_longer(void)
{
    static const int a[] = {1, 2}, b[] = {3, 4, 5, 6}, w[] = {1, 2, 3, 4, 5, 6};
    do_merge(a, 2, b, 4, w);
}
static void t_b_first(void)
{
    static const int a[] = {10, 20}, b[] = {1, 2, 3}, w[] = {1, 2, 3, 10, 20};
    do_merge(a, 2, b, 3, w);
}
static void t_negatives(void)
{
    static const int a[] = {INT_MIN, -5, 0}, b[] = {-7, -5, INT_MAX}, w[] = {INT_MIN, -7, -5, -5, 0, INT_MAX};
    do_merge(a, 3, b, 3, w);
}
static void t_random(void)
{
    static int a[300], b[300], w[600];
    size_t na = 0, nb = 0, i, j, k;
    unsigned x = 12345;
    int va = -1000, vb = -1000;
    for (i = 0; i < 257; i++) { x = x * 1103515245u + 12345u; va += (int)(x >> 28); a[na++] = va; }
    for (i = 0; i < 199; i++) { x = x * 1103515245u + 12345u; vb += (int)(x >> 27); b[nb++] = vb; }
    for (i = j = k = 0; k < na + nb; k++)
        w[k] = (j >= nb || (i < na && a[i] <= b[j])) ? a[i++] : b[j++];
    do_merge(a, na, b, nb, w);
}
static void t_unique_edges(void)
{
    int one[] = {42}, same[] = {3, 3, 3, 3}, distinct[] = {-2, 0, 5};
    int dummy[1] = {9};
    CHECK_INT(unique(dummy, 0), 0);
    CHECK_INT(unique(one, 1), 1);
    CHECK_INT(one[0], 42);
    CHECK_INT(unique(same, 4), 1);
    CHECK_INT(same[0], 3);
    CHECK_INT(unique(distinct, 3), 3);
    CHECK(distinct[0] == -2 && distinct[1] == 0 && distinct[2] == 5);
}
static void t_unique_tail_runs(void)
{
    int a[] = {INT_MIN, INT_MIN, -1, 0, 0, 1, INT_MAX, INT_MAX};
    static const int w[] = {INT_MIN, -1, 0, 1, INT_MAX};
    size_t k = unique(a, 8), i;
    CHECK_INT(k, 5);
    for (i = 0; i < 5; i++) CHECK_INT(a[i], w[i]);
}

TESTS {
    VISIBLE("merge example", t_example),
    VISIBLE("unique example", t_unique_example),
    VISIBLE("both empty", t_both_empty),
    HIDDEN("one side empty", t_one_empty),
    HIDDEN("b outlasts a", t_b_longer),
    HIDDEN("all of b comes first", t_b_first),
    HIDDEN("negatives and extremes", t_negatives),
    HIDDEN("long random inputs", t_random),
    HIDDEN("unique: empty, single, all equal", t_unique_edges),
    HIDDEN("unique: runs at both ends", t_unique_tail_runs),
} END_TESTS
