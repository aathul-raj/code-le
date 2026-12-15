#include "test.h"
#include <stddef.h>

size_t layout(const char *fields, size_t *offsets, size_t *align);
size_t min_size(const char *fields);

static size_t off[64], al;

static int expect(int line, const char *f, size_t size, size_t align, const size_t *offs, size_t n)
{
    size_t i, got;
    for (i = 0; i < 64; i++) off[i] = 777;
    al = 777;
    got = layout(f, off, &al);
    if (got != size) { codele_fail(line, "layout(\"%s\"): size %zu, want %zu", f, got, size); return 0; }
    if (al != align) { codele_fail(line, "layout(\"%s\"): align %zu, want %zu", f, al, align); return 0; }
    for (i = 0; i < n; i++)
        if (off[i] != offs[i]) {
            codele_fail(line, "layout(\"%s\"): offsets[%zu] is %zu, want %zu", f, i, off[i], offs[i]);
            return 0;
        }
    return 1;
}
#define EXPECT(f, size, align, ...)                                              \
    do {                                                                         \
        static const size_t o_[] = {__VA_ARGS__};                                \
        if (!expect(__LINE__, f, size, align, o_, sizeof o_ / sizeof o_[0])) return; \
    } while (0)

static void t_basic(void)
{
    EXPECT("cic", 12, 4, 0, 4, 8);
    EXPECT("dcs", 16, 8, 0, 8, 10);
}
static void t_arrays(void)
{
    EXPECT("c3i", 8, 4, 0, 4);
    EXPECT("c", 1, 1, 0);
}
static void t_min(void)
{
    CHECK_INT(min_size("cic"), 8);
    CHECK_INT(min_size("pcpc"), 24);
}
static void t_no_padding(void)
{
    EXPECT("iii", 12, 4, 0, 4, 8);
    EXPECT("ccc", 3, 1, 0, 1, 2);
    EXPECT("lis", 16, 8, 0, 8, 12);
    EXPECT("dfc", 16, 8, 0, 8, 12);
}
static void t_tail(void)
{
    EXPECT("ic", 8, 4, 0, 4);
    EXPECT("sc", 4, 2, 0, 2);
    EXPECT("pc", 16, 8, 0, 8);
    EXPECT("c5s", 8, 2, 0, 6);
}
static void t_mixed(void)
{
    EXPECT("cdsic3", 32, 8, 0, 8, 16, 20, 24);
    EXPECT("cscicl", 24, 8, 0, 2, 4, 8, 12, 16);
    EXPECT("pcpc", 32, 8, 0, 8, 16, 24);
    EXPECT("fcd", 16, 8, 0, 4, 8);
}
static void t_counts(void)
{
    EXPECT("c17l", 32, 8, 0, 24);
    EXPECT("i10c", 44, 4, 0, 40);
    EXPECT("c1000d", 1008, 8, 0, 1000);
    EXPECT("s3c2p2", 24, 8, 0, 6, 8);
}
static void t_real_compiler(void)
{
    /* What this site's compiler actually does, for types whose size doesn't
       depend on the pointer width. */
    struct r1 { char a; double b; short c; int d; char e[3]; };
    struct r2 { short a; char b[5]; long long c; float d; };
    static const char *f1 = "cdsic3", *f2 = "sc5lf";
    size_t o1[] = {offsetof(struct r1, a), offsetof(struct r1, b), offsetof(struct r1, c),
                   offsetof(struct r1, d), offsetof(struct r1, e)};
    size_t o2[] = {offsetof(struct r2, a), offsetof(struct r2, b), offsetof(struct r2, c),
                   offsetof(struct r2, d)};
    if (!expect(__LINE__, f1, sizeof(struct r1), _Alignof(struct r1), o1, 5)) return;
    if (!expect(__LINE__, f2, sizeof(struct r2), _Alignof(struct r2), o2, 4)) return;
}
static void t_min_more(void)
{
    CHECK_INT(min_size("c"), 1);
    CHECK_INT(min_size("cs"), 4);
    CHECK_INT(min_size("cdsic3"), 24);
    CHECK_INT(min_size("iii"), 12);
    CHECK_INT(min_size("c3"), 3);
    CHECK_INT(min_size("dc9"), 24);
    CHECK_INT(min_size("scscsc"), 10);
}
static void t_min_never_bigger(void)
{
    static const char *f[] = {"cic", "dcs", "pcpc", "c17l", "i10c", "s3c2p2", "fcd", "cscicl"};
    size_t i;
    for (i = 0; i < sizeof f / sizeof f[0]; i++) {
        size_t m = min_size(f[i]), s = layout(f[i], off, &al);
        CHECK_MSG(m <= s, "min_size(\"%s\") = %zu is bigger than its declared-order size %zu", f[i], m, s);
        CHECK_MSG(m % al == 0, "min_size(\"%s\") = %zu isn't a multiple of the alignment %zu", f[i], m, al);
    }
}

TESTS {
    VISIBLE("padding between members", t_basic),
    VISIBLE("arrays and a single char", t_arrays),
    VISIBLE("min_size examples", t_min),
    HIDDEN("structs with no padding", t_no_padding),
    HIDDEN("tail padding", t_tail),
    HIDDEN("mixed members", t_mixed),
    HIDDEN("multi-digit counts", t_counts),
    HIDDEN("agrees with the real compiler", t_real_compiler),
    HIDDEN("min_size more", t_min_more),
    HIDDEN("min_size is a valid size", t_min_never_bigger),
} END_TESTS
