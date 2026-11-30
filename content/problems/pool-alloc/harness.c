#include "test.h"
#include "problem.h"

#define PTR sizeof(void *)
#define CANARY 0x3c
static unsigned char raw[8192 + 64];
static size_t lo_ok, hi_ok;   /* the byte range [lo_ok, hi_ok) of raw the pool may touch */

/* Returns a buffer at a chosen misalignment (mis bytes past a 64-aligned address). */
static unsigned char *buf_at(size_t mis)
{
    uintptr_t r = (uintptr_t)raw;
    memset(raw, CANARY, sizeof raw);
    return raw + ((0 - r) & 63) + mis;
}

static void allow(const Pool *p)
{
    lo_ok = (size_t)(p->base - raw);
    hi_ok = lo_ok + p->nblocks * p->stride;
}

static int outside_ok(void)
{
    size_t i;
    for (i = 0; i < sizeof raw; i++) {
        if (i >= lo_ok && i < hi_ok) continue;
        if (raw[i] != CANARY) return 0;
    }
    return 1;
}

static void *link_of(const void *blk)
{
    void *n;
    memcpy(&n, blk, sizeof n);
    return n;
}

static size_t round_up(size_t n) { if (n == 0) n = 1; return (n + PTR - 1) / PTR * PTR; }

static void t_example(void)
{
    Pool p;
    unsigned char *b = buf_at(1);
    unsigned char *x, *y;
    size_t want_stride = round_up(10);
    unsigned char *want_base = b + PTR - 1;
    size_t want_n = (size_t)(b + 64 - want_base) / want_stride;
    (void)codele_quote;
    CHECK_UINT(pool_init(&p, b, 64, 10), want_n);
    CHECK_UINT(p.stride, want_stride);
    CHECK_MSG(p.base == want_base, "base should be the first pointer-aligned address in buf");
    CHECK_UINT(p.nblocks, want_n);
    allow(&p);
    x = pool_alloc(&p);
    y = pool_alloc(&p);
    CHECK(x == want_base);
    CHECK(y == want_base + want_stride);
    pool_free(&p, x);
    CHECK(pool_alloc(&p) == x);
    CHECK(pool_owns(&p, y));
    CHECK(!pool_owns(&p, y + 1));
    pool_free(&p, y + 1);
    CHECK_UINT(p.invalid_frees, 1);
    pool_free(&p, y);
    pool_free(&p, y);
    CHECK_UINT(p.invalid_frees, 2);
    CHECK_UINT(p.in_use, 1);
    CHECK(outside_ok());
}

static void t_exhaust(void)
{
    Pool p;
    unsigned char *b = buf_at(0);
    void *blk[16];
    size_t n, i;
    n = pool_init(&p, b, 8 * 32, 32);
    CHECK_UINT(n, 8);
    allow(&p);
    for (i = 0; i < 8; i++) {
        blk[i] = pool_alloc(&p);
        CHECK_MSG(blk[i] == b + i * 32, "alloc %u should return block %u", (unsigned)i, (unsigned)i);
        memset(blk[i], (int)i + 1, 32);
    }
    CHECK(pool_alloc(&p) == NULL);
    CHECK_UINT(p.in_use, 8);
    CHECK(p.free_list == NULL);
    for (i = 0; i < 8; i++) {
        size_t j;
        for (j = 0; j < 32; j++) CHECK_MSG(((unsigned char *)blk[i])[j] == i + 1, "block %u overlaps another", (unsigned)i);
    }
    CHECK(outside_ok());
}

static void t_lifo(void)
{
    Pool p;
    unsigned char *b = buf_at(0);
    void *a, *c, *d;
    pool_init(&p, b, 256, 16);
    a = pool_alloc(&p); c = pool_alloc(&p); d = pool_alloc(&p);
    pool_free(&p, a);
    pool_free(&p, d);
    CHECK_MSG(pool_alloc(&p) == d, "most recently freed block must come back first");
    CHECK(pool_alloc(&p) == a);
    (void)c;
    CHECK_UINT(p.in_use, 3);
}

static void t_misaligned(void)
{
    size_t mis;
    for (mis = 1; mis < PTR + 3; mis++) {
        Pool p;
        unsigned char *b = buf_at(mis);
        size_t n = pool_init(&p, b, 100, PTR);
        CHECK_MSG((uintptr_t)p.base % PTR == 0, "base misaligned for buf offset %u", (unsigned)mis);
        CHECK_MSG(p.base >= b && p.base < b + PTR, "base is not the first aligned address");
        CHECK_UINT(n, (size_t)(b + 100 - p.base) / PTR);
        allow(&p);
        while (pool_alloc(&p)) {}
        CHECK(outside_ok());
    }
}

static void t_tiny_blocks(void)
{
    Pool p;
    unsigned char *b = buf_at(0);
    size_t n;
    n = pool_init(&p, b, 10 * PTR, 1);
    CHECK_UINT(p.stride, PTR);
    CHECK_UINT(n, 10);
    n = pool_init(&p, b, 10 * PTR, 0);
    CHECK_MSG(p.stride == PTR, "block_size 0 counts as 1");
    CHECK_UINT(n, 10);
    n = pool_init(&p, b, 64, PTR + 1);
    CHECK_UINT(p.stride, 2 * PTR);
    CHECK_UINT(n, 64 / (2 * PTR));
}

static void t_threaded(void)
{
    Pool p;
    unsigned char *b = buf_at(0);
    size_t i;
    void *x, *y;
    pool_init(&p, b, 6 * 24, 24);
    CHECK(p.free_list == b);
    for (i = 0; i < 6; i++)
        CHECK_MSG(link_of(b + i * 24) == (i + 1 < 6 ? (void *)(b + (i + 1) * 24) : NULL),
                  "free block %u must store the address of block %u in its first bytes", (unsigned)i, (unsigned)i + 1);
    x = pool_alloc(&p);
    y = pool_alloc(&p);
    CHECK(p.free_list == b + 48);
    pool_free(&p, x);
    CHECK(p.free_list == x);
    CHECK_MSG(link_of(x) == b + 48, "freed block must link to the old free list head");
    pool_free(&p, y);
    CHECK(p.free_list == y && link_of(y) == x);
}

static void t_double_free(void)
{
    Pool p;
    unsigned char *b = buf_at(0);
    void *a, *c;
    pool_init(&p, b, 128, 16);
    a = pool_alloc(&p);
    c = pool_alloc(&p);
    pool_free(&p, a);
    pool_free(&p, a);
    CHECK_UINT(p.invalid_frees, 1);
    CHECK_UINT(p.in_use, 1);
    CHECK(pool_alloc(&p) == a);
    CHECK_MSG(pool_alloc(&p) != a, "double free put the block on the free list twice");
    pool_free(&p, b + 7 * 16);   /* never allocated */
    CHECK_UINT(p.invalid_frees, 2);
    (void)c;
}

static void t_interior(void)
{
    Pool p;
    unsigned char *b = buf_at(0);
    void *a, *c, *d;
    pool_init(&p, b, 4 * 32, 32);
    a = pool_alloc(&p);
    c = pool_alloc(&p);
    pool_free(&p, (unsigned char *)c + 8);
    pool_free(&p, (unsigned char *)a + 31);
    CHECK_UINT(p.invalid_frees, 2);
    CHECK_UINT(p.in_use, 2);
    d = pool_alloc(&p);
    CHECK_MSG(d == b + 64, "interior-pointer free must not release a block");
}

static void t_foreign(void)
{
    Pool p;
    static unsigned char elsewhere[64];
    int local;
    unsigned char *b = buf_at(0);
    pool_init(&p, b, 128, 16);
    pool_alloc(&p);
    pool_free(&p, NULL);
    CHECK_UINT(p.invalid_frees, 0);
    pool_free(&p, elsewhere);
    pool_free(&p, &local);
    CHECK_UINT(p.invalid_frees, 2);
    CHECK(!pool_owns(&p, elsewhere));
    CHECK(!pool_owns(&p, &local));
    CHECK(!pool_owns(&p, NULL));
    CHECK_UINT(p.in_use, 1);
}

static void t_owns_edges(void)
{
    Pool p;
    unsigned char *b = buf_at(1);
    size_t n;
    n = pool_init(&p, b, 1 + 3 * 16 + 10, 16);   /* slack at the end */
    CHECK(n == (size_t)(b + 59 - p.base) / 16);
    CHECK(pool_owns(&p, p.base));
    CHECK(pool_owns(&p, p.base + (n - 1) * 16));
    CHECK_MSG(!pool_owns(&p, p.base + n * 16), "one-past-the-end is not a block");
    CHECK_MSG(!pool_owns(&p, p.base - 1), "padding before base is not a block");
    CHECK(!pool_owns(&p, b));
    CHECK(!pool_owns(&p, p.base + 1));
    CHECK(!pool_owns(&p, p.base + 16 + PTR));
    CHECK_MSG(!pool_owns(&p, p.base + (n - 1) * 16 + 15), "last byte of the last block is interior");
}

static void t_too_small(void)
{
    Pool p;
    unsigned char *b = buf_at(1);
    CHECK_UINT(pool_init(&p, b, PTR - 1, 1), 0);   /* only padding */
    CHECK(pool_alloc(&p) == NULL);
    CHECK(!pool_owns(&p, b + PTR - 1));
    CHECK_UINT(pool_init(&p, b, 30, 64), 0);
    CHECK(pool_alloc(&p) == NULL);
    pool_free(&p, b);
    CHECK_UINT(p.invalid_frees, 1);
    CHECK_UINT(pool_init(&p, NULL, 0, 8), 0);
    CHECK(pool_alloc(&p) == NULL);
}

static void t_huge_block(void)
{
    Pool p;
    unsigned char *b = buf_at(0);
    CHECK_MSG(pool_init(&p, b, 512, SIZE_MAX) == 0, "rounding SIZE_MAX up must not wrap to a small stride");
    CHECK(pool_alloc(&p) == NULL);
    CHECK_UINT(pool_init(&p, b, 512, SIZE_MAX - 1), 0);
    CHECK(pool_alloc(&p) == NULL);
}

static void t_cap(void)
{
    Pool p;
    unsigned char *b = buf_at(0);
    size_t n = pool_init(&p, b, 8192, 1), i;
    CHECK_UINT(n, POOL_MAX_BLOCKS);
    allow(&p);
    for (i = 0; i < POOL_MAX_BLOCKS; i++) CHECK(pool_alloc(&p) != NULL);
    CHECK(pool_alloc(&p) == NULL);
    CHECK(!pool_owns(&p, p.base + POOL_MAX_BLOCKS * PTR));
    CHECK(outside_ok());
}

static void t_random(void)
{
    Pool p;
    unsigned char *b = buf_at(3);
    static unsigned char *held[64];
    static int tag[64];
    size_t nh = 0, n, step, i;
    uint32_t s = 31337;
    n = pool_init(&p, b, 40 * 20 + 5, 20);
    allow(&p);
    for (step = 0; step < 3000; step++) {
        s = s * 1664525u + 1013904223u;
        if ((s >> 20) % 3 != 0 && nh < 64) {
            unsigned char *q = pool_alloc(&p);
            if (nh == n) { CHECK_MSG(q == NULL, "alloc from a full pool"); continue; }
            CHECK_MSG(q != NULL, "step %u: alloc failed with %u of %u in use", (unsigned)step, (unsigned)nh, (unsigned)n);
            CHECK_MSG(pool_owns(&p, q), "pool_alloc returned a pointer it does not own");
            for (i = 0; i < nh; i++) CHECK_MSG(held[i] != q, "block handed out twice");
            tag[nh] = (int)(step & 0xff);
            memset(q, tag[nh], 20);
            held[nh++] = q;
        } else if (nh) {
            size_t k = (s >> 8) % nh, j;
            for (j = 0; j < 20; j++) CHECK_MSG(held[k][j] == (unsigned char)tag[k], "block contents overwritten");
            pool_free(&p, held[k]);
            if ((s & 7) == 0) pool_free(&p, held[k]);       /* deliberate double free */
            held[k] = held[--nh]; tag[k] = tag[nh];
        }
        CHECK_UINT(p.in_use, nh);
    }
    CHECK(outside_ok());
}

TESTS {
    VISIBLE("example from the statement", t_example),
    VISIBLE("allocate every block, then NULL", t_exhaust),
    VISIBLE("freed blocks come back LIFO", t_lifo),
    HIDDEN("buffer starts at a misaligned address", t_misaligned),
    HIDDEN("block_size smaller than a pointer, and rounding", t_tiny_blocks),
    HIDDEN("free list is threaded through the blocks", t_threaded),
    HIDDEN("double free is counted and ignored", t_double_free),
    HIDDEN("interior-pointer free is counted and ignored", t_interior),
    HIDDEN("NULL and foreign pointers", t_foreign),
    HIDDEN("pool_owns at the edges", t_owns_edges),
    HIDDEN("buffer too small for one block", t_too_small),
    HIDDEN("block_size near SIZE_MAX", t_huge_block),
    HIDDEN("capped at POOL_MAX_BLOCKS", t_cap),
    HIDDEN("random alloc/free with double frees", t_random),
} END_TESTS
