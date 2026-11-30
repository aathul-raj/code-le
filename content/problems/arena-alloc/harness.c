#include "test.h"
#include "problem.h"

/* One big static region. Tests carve buffers out of it at known alignments,
   and everything outside the arena's [base, base + cap) is a canary. */
#define CANARY 0xa5
static unsigned char raw[3 * 4096 + 256];

static unsigned char *aligned_at(size_t align, size_t extra)
{
    uintptr_t r = (uintptr_t)raw;
    size_t pad = (size_t)((0 - r) & (uintptr_t)(align - 1));
    memset(raw, CANARY, sizeof raw);
    return raw + pad + extra;
}

static int canaries_ok(const Arena *a)
{
    size_t i;
    for (i = 0; i < sizeof raw; i++) {
        unsigned char *p = raw + i;
        if (p >= a->base && p < a->base + a->cap) continue;
        if (raw[i] != CANARY) return 0;
    }
    return 1;
}

static int is_aligned(const void *p, size_t align)
{
    (void)codele_quote; /* test.h helper only CHECK_STR uses */
    return (uintptr_t)p % align == 0;
}

static void t_example(void)
{
    Arena a;
    unsigned char *b = aligned_at(64, 0);
    ArenaMark m;
    arena_init(&a, b, 64);
    CHECK(arena_alloc(&a, 3, 1) == b);
    CHECK_UINT(a.used, 3);
    CHECK(arena_alloc(&a, 8, 8) == b + 8);
    CHECK_UINT(a.used, 16);
    m = arena_mark(&a);
    CHECK_UINT(m, 16);
    CHECK(arena_alloc(&a, 48, 4) == b + 16);
    CHECK_UINT(a.used, 64);
    CHECK(arena_alloc(&a, 1, 1) == NULL);
    arena_release(&a, m);
    CHECK_UINT(a.used, 16);
    CHECK(arena_alloc(&a, 4, 3) == NULL);
    CHECK_UINT(a.used, 16);
}

static void t_bad_args(void)
{
    Arena a;
    unsigned char *b = aligned_at(16, 0);
    arena_init(&a, b, 128);
    CHECK_MSG(arena_alloc(&a, 8, 0) == NULL, "align 0 must be rejected");
    CHECK_MSG(arena_alloc(&a, 8, 3) == NULL, "align 3 must be rejected");
    CHECK_MSG(arena_alloc(&a, 8, 12) == NULL, "align 12 must be rejected");
    CHECK_MSG(arena_alloc(&a, 8, 24) == NULL, "align 24 must be rejected");
    CHECK_MSG(arena_alloc(&a, 0, 8) == NULL, "size 0 must be rejected");
    CHECK_UINT(a.used, 0);
}

static void t_disjoint(void)
{
    Arena a;
    unsigned char *b = aligned_at(16, 0);
    unsigned char *p, *q, *r;
    arena_init(&a, b, 256);
    p = arena_alloc(&a, 10, 2);
    q = arena_alloc(&a, 10, 16);
    r = arena_alloc(&a, 1, 1);
    CHECK(p && q && r);
    CHECK_MSG(is_aligned(q, 16), "16-aligned block at %p", (void *)q);
    CHECK_MSG(q >= p + 10, "blocks overlap");
    CHECK_MSG(r >= q + 10, "blocks overlap");
    CHECK(q == b + 16);
    CHECK(r == b + 26);
}

static void t_odd_base(void)
{
    Arena a;
    unsigned char *b = aligned_at(64, 1); /* base is 1 mod 64 */
    unsigned char *p, *q;
    arena_init(&a, b, 100);
    p = arena_alloc(&a, 8, 8);
    CHECK_MSG(p != NULL, "allocation failed");
    CHECK_MSG(is_aligned(p, 8), "address %% 8 = %u", (unsigned)((uintptr_t)p % 8));
    CHECK_MSG(p == b + 7, "expected the first 8-aligned address, base+7, got base+%u",
              (unsigned)(p - b));
    CHECK_UINT(a.used, 15);
    q = arena_alloc(&a, 4, 64);
    CHECK_MSG(q == b + 63, "expected base+63, got base+%u", (unsigned)(q - b));
    CHECK(is_aligned(q, 64));
}

static void t_exact_fit(void)
{
    Arena a;
    unsigned char *b = aligned_at(64, 0);
    arena_init(&a, b, 48);
    CHECK(arena_alloc(&a, 48, 16) == b);
    CHECK_UINT(a.used, 48);
    CHECK(arena_alloc(&a, 1, 1) == NULL);
    arena_reset(&a);
    CHECK(arena_alloc(&a, 40, 1) == b);
    CHECK_MSG(arena_alloc(&a, 8, 8) == b + 40, "8 bytes at offset 40 fit exactly");
    CHECK(canaries_ok(&a));
}

static void t_pad_too_big(void)
{
    Arena a;
    unsigned char *b = aligned_at(64, 0);
    arena_init(&a, b, 64);
    CHECK(arena_alloc(&a, 61, 1) == b);
    CHECK_MSG(arena_alloc(&a, 1, 8) == NULL, "padding to 64 leaves no room");
    CHECK_MSG(arena_alloc(&a, 1, 256) == NULL, "padding alone exceeds remaining space");
    CHECK_MSG(a.used == 61, "failed allocation changed used to %u", (unsigned)a.used);
    CHECK_MSG(arena_alloc(&a, 3, 1) == b + 61, "failed allocations must not consume padding");
}

static void t_huge(void)
{
    Arena a;
    unsigned char *b = aligned_at(16, 0);
    arena_init(&a, b, 64);
    CHECK(arena_alloc(&a, 5, 1) == b);
    CHECK_MSG(arena_alloc(&a, SIZE_MAX, 1) == NULL, "SIZE_MAX must not fit");
    CHECK_MSG(arena_alloc(&a, SIZE_MAX - 2, 8) == NULL, "SIZE_MAX - 2 wrapped around");
    CHECK_MSG(arena_alloc(&a, 8, (SIZE_MAX >> 1) + 1) == NULL, "huge alignment must not fit");
    CHECK_UINT(a.used, 5);
    CHECK(canaries_ok(&a));
}

static void t_page_align(void)
{
    Arena a;
    unsigned char *b = aligned_at(4096, 100);
    unsigned char *p;
    arena_init(&a, b, 2 * 4096 - 200);
    p = arena_alloc(&a, 16, 4096);
    CHECK_MSG(p != NULL, "4096-aligned block should fit");
    CHECK(is_aligned(p, 4096));
    CHECK_MSG(p == b + 4096 - 100, "expected the first page boundary");
    CHECK_MSG(arena_alloc(&a, 1, 4096) == NULL, "second page boundary is past the end");
}

static void t_reset(void)
{
    Arena a;
    unsigned char *b = aligned_at(16, 3);
    void *first;
    arena_init(&a, b, 64);
    first = arena_alloc(&a, 4, 4);
    CHECK(arena_alloc(&a, 30, 2) != NULL);
    arena_reset(&a);
    CHECK_UINT(a.used, 0);
    CHECK(arena_alloc(&a, 4, 4) == first);
}

static void t_nested_marks(void)
{
    Arena a;
    unsigned char *b = aligned_at(16, 0);
    ArenaMark outer, inner;
    void *p, *q;
    arena_init(&a, b, 256);
    arena_alloc(&a, 10, 1);
    outer = arena_mark(&a);
    p = arena_alloc(&a, 20, 4);
    inner = arena_mark(&a);
    q = arena_alloc(&a, 30, 8);
    arena_release(&a, inner);
    CHECK(arena_alloc(&a, 30, 8) == q);
    arena_release(&a, outer);
    CHECK_UINT(a.used, 10);
    CHECK(arena_alloc(&a, 20, 4) == p);
}

static void t_stale_mark(void)
{
    Arena a;
    unsigned char *b = aligned_at(16, 0);
    ArenaMark outer, inner;
    arena_init(&a, b, 256);
    outer = arena_mark(&a);
    arena_alloc(&a, 40, 1);
    inner = arena_mark(&a);
    arena_alloc(&a, 40, 1);
    arena_release(&a, outer);
    arena_alloc(&a, 8, 1);
    arena_release(&a, inner); /* stale: 40 > used == 8 */
    CHECK_MSG(a.used == 8, "stale mark moved used from 8 to %u", (unsigned)a.used);
    arena_reset(&a);
    arena_release(&a, inner);
    CHECK_UINT(a.used, 0);
}

static void t_zero_cap(void)
{
    Arena a;
    arena_init(&a, NULL, 0);
    CHECK(arena_alloc(&a, 1, 1) == NULL);
    CHECK_UINT(a.used, 0);
    arena_reset(&a);
    CHECK_UINT(arena_mark(&a), 0);
}

static void t_stress(void)
{
    static unsigned char *ptrs[400];
    static size_t sizes[400];
    Arena a;
    unsigned char *b = aligned_at(64, 5);
    uint32_t s = 12345;
    size_t n = 0, i, j;
    arena_init(&a, b, 3 * 4096);
    for (;;) {
        size_t size, align;
        unsigned char *p;
        s = s * 1103515245u + 12345u;
        size = 1 + (s >> 16) % 61;
        align = (size_t)1 << ((s >> 8) % 7);
        p = arena_alloc(&a, size, align);
        if (!p) break;
        CHECK_MSG(n < 400, "too many allocations succeeded");
        CHECK_MSG(is_aligned(p, align), "block %u misaligned for %u", (unsigned)n, (unsigned)align);
        CHECK_MSG(p >= b && p + size <= b + a.cap, "block %u outside the buffer", (unsigned)n);
        memset(p, (int)(n & 0x7f), size);
        ptrs[n] = p; sizes[n] = size; n++;
    }
    CHECK_MSG(n > 100, "only %u allocations succeeded", (unsigned)n);
    for (i = 0; i < n; i++)
        for (j = 0; j < sizes[i]; j++)
            CHECK_MSG(ptrs[i][j] == (i & 0x7f), "block %u was overwritten (overlap)", (unsigned)i);
    CHECK_MSG(canaries_ok(&a), "wrote outside [base, base + cap)");
}

TESTS {
    VISIBLE("example from the statement", t_example),
    VISIBLE("bad alignment and size 0", t_bad_args),
    VISIBLE("blocks are aligned and disjoint", t_disjoint),
    HIDDEN("odd buffer address: align the address, not the offset", t_odd_base),
    HIDDEN("exact fit succeeds", t_exact_fit),
    HIDDEN("padding alone exceeds remaining space", t_pad_too_big),
    HIDDEN("SIZE_MAX sizes and alignments do not wrap", t_huge),
    HIDDEN("4096-byte alignment", t_page_align),
    HIDDEN("reset reuses the buffer", t_reset),
    HIDDEN("nested marks", t_nested_marks),
    HIDDEN("stale mark is ignored", t_stale_mark),
    HIDDEN("zero-capacity arena", t_zero_cap),
    HIDDEN("random sizes and alignments, no overlap", t_stress),
} END_TESTS
