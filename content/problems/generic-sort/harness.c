#include "test.h"
#include <stddef.h>

typedef int (*cmp_fn)(const void *a, const void *b);
void isort(void *base, size_t n, size_t size, cmp_fn cmp);
void *bsearch_first(const void *key, const void *base, size_t n, size_t size, cmp_fn cmp);

static long ncmp;
static const void *lo_bound, *hi_bound;

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    ncmp++;
    return (x > y) - (x < y);
}

struct person { int age; char name[8]; };
static int by_age(const void *a, const void *b)
{
    const struct person *p = a, *q = b;
    return (p->age > q->age) - (p->age < q->age);
}

static int bad_ptr;
static int by_byte(const void *a, const void *b)
{
    const unsigned char *x = a, *y = b;
    if (lo_bound && ((const char *)a < (const char *)lo_bound || (const char *)a >= (const char *)hi_bound ||
                     (const char *)b < (const char *)lo_bound || (const char *)b >= (const char *)hi_bound))
        bad_ptr = 1;
    return (*x > *y) - (*x < *y);
}

static int by_str(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/* 3-byte records ordered by their first byte; the rest identifies them. */
struct tri { unsigned char key, id1, id2; };
static int by_tri(const void *a, const void *b)
{
    const struct tri *p = a, *q = b;
    return (p->key > q->key) - (p->key < q->key);
}

static unsigned rng = 12345;
static unsigned next(void) { rng = rng * 1103515245u + 12345u; return rng >> 16; }

static void t_ints(void)
{
    int v[] = {3, 1, 2};
    isort(v, 3, sizeof v[0], cmp_int);
    CHECK(v[0] == 1 && v[1] == 2 && v[2] == 3);
}
static void t_stable(void)
{
    struct person ps[] = {{30, "ann"}, {25, "bob"}, {30, "cy"}, {25, "di"}};
    isort(ps, 4, sizeof ps[0], by_age);
    CHECK_STR(ps[0].name, "bob");
    CHECK_STR(ps[1].name, "di");
    CHECK_STR(ps[2].name, "ann");
    CHECK_STR(ps[3].name, "cy");
}
static void t_bsearch(void)
{
    int w[] = {1, 2, 2, 2, 5}, k = 2, m = 3;
    CHECK(bsearch_first(&k, w, 5, sizeof w[0], cmp_int) == &w[1]);
    CHECK(bsearch_first(&m, w, 5, sizeof w[0], cmp_int) == NULL);
}
static void t_edges(void)
{
    int v[] = {5}, k = 5;
    isort(v, 1, sizeof v[0], cmp_int);
    isort(NULL, 0, sizeof v[0], cmp_int);
    CHECK_INT(v[0], 5);
    CHECK(bsearch_first(&k, NULL, 0, sizeof v[0], cmp_int) == NULL);
    CHECK(bsearch_first(&k, v, 1, sizeof v[0], cmp_int) == &v[0]);
}
static void t_random_ints(void)
{
    static int v[300];
    int i;
    for (i = 0; i < 300; i++) v[i] = (int)(next() % 2001) - 1000;
    v[7] = -2147483647 - 1;
    v[100] = 2147483647;
    isort(v, 300, sizeof v[0], cmp_int);
    for (i = 1; i < 300; i++) CHECK_MSG(v[i - 1] <= v[i], "not sorted at index %d", i);
    CHECK_INT(v[0], -2147483647 - 1);
    CHECK_INT(v[299], 2147483647);
}
static void t_odd_size(void)
{
    struct tri t[40];
    int i;
    CHECK_INT(sizeof(struct tri), 3);
    for (i = 0; i < 40; i++) {
        t[i].key = (unsigned char)(next() % 5);
        t[i].id1 = (unsigned char)i;
        t[i].id2 = (unsigned char)(200 - i);
    }
    isort(t, 40, sizeof t[0], by_tri);
    for (i = 1; i < 40; i++) {
        CHECK_MSG(t[i - 1].key <= t[i].key, "not sorted at %d", i);
        if (t[i - 1].key == t[i].key)
            CHECK_MSG(t[i - 1].id1 < t[i].id1, "equal keys out of original order at %d (not stable)", i);
    }
    for (i = 0; i < 40; i++)
        CHECK_MSG(t[i].id1 + t[i].id2 == 200, "element %d was torn apart: its bytes got mixed up", i);
}
static void t_stable_big(void)
{
    static struct person ps[64];
    int i;
    for (i = 0; i < 64; i++) {
        ps[i].age = (int)(next() % 4);
        ps[i].name[0] = (char)i;
    }
    isort(ps, 64, sizeof ps[0], by_age);
    for (i = 1; i < 64; i++)
        if (ps[i - 1].age == ps[i].age)
            CHECK_MSG(ps[i - 1].name[0] < ps[i].name[0], "equal ages reordered at %d (not stable)", i);
}
static void t_strings(void)
{
    const char *s[] = {"pear", "apple", "fig", "banana", "apple"};
    const char *k = "fig";
    isort(s, 5, sizeof s[0], by_str);
    CHECK_STR(s[0], "apple");
    CHECK_STR(s[1], "apple");
    CHECK_STR(s[2], "banana");
    CHECK_STR(s[3], "fig");
    CHECK_STR(s[4], "pear");
    CHECK(bsearch_first(&k, s, 5, sizeof s[0], by_str) == &s[3]);
}
static void t_bytes_in_bounds(void)
{
    unsigned char b[50];
    int i;
    for (i = 0; i < 50; i++) b[i] = (unsigned char)(next() & 0xff);
    lo_bound = b;
    hi_bound = b + 50;
    bad_ptr = 0;
    isort(b, 50, 1, by_byte);
    lo_bound = NULL;
    CHECK_MSG(!bad_ptr, "cmp was called with a pointer outside the array");
    for (i = 1; i < 50; i++) CHECK(b[i - 1] <= b[i]);
}
static void t_bsearch_first(void)
{
    static int w[1000];
    int i, k;
    for (i = 0; i < 1000; i++) w[i] = i / 10;
    for (k = 0; k < 100; k += 7)
        CHECK_MSG(bsearch_first(&k, w, 1000, sizeof w[0], cmp_int) == &w[k * 10], "wrong element for key %d", k);
    k = -1;
    CHECK(bsearch_first(&k, w, 1000, sizeof w[0], cmp_int) == NULL);
    k = 100;
    CHECK(bsearch_first(&k, w, 1000, sizeof w[0], cmp_int) == NULL);
}
static void t_bsearch_log(void)
{
    static int w[4096];
    int i, k = 7;
    void *r;
    for (i = 0; i < 4096; i++) w[i] = 7;
    ncmp = 0;
    r = bsearch_first(&k, w, 4096, sizeof w[0], cmp_int);
    CHECK(r == &w[0]);
    CHECK_MSG(ncmp <= 16, "%ld comparisons on 4096 equal elements; want O(log n), at most 16", ncmp);
    k = 8;
    ncmp = 0;
    CHECK(bsearch_first(&k, w, 4096, sizeof w[0], cmp_int) == NULL);
    CHECK_MSG(ncmp <= 16, "%ld comparisons; want at most 16", ncmp);
}

TESTS {
    VISIBLE("sort ints", t_ints),
    VISIBLE("stable sort of structs", t_stable),
    VISIBLE("bsearch_first", t_bsearch),
    HIDDEN("zero and one element", t_edges),
    HIDDEN("300 random ints with extremes", t_random_ints),
    HIDDEN("3-byte elements", t_odd_size),
    HIDDEN("stability with many duplicates", t_stable_big),
    HIDDEN("array of strings", t_strings),
    HIDDEN("callbacks get pointers into the array", t_bytes_in_bounds),
    HIDDEN("first of each run", t_bsearch_first),
    HIDDEN("logarithmic comparisons", t_bsearch_log),
} END_TESTS
