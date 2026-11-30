#include "test.h"
#include "problem.h"

/* Storage lives in the middle of a canary-filled region. */
#define CANARY 0xc3
#define GUARD 16
static uint8_t region[GUARD + 4096 + GUARD];
static uint8_t *const st = region + GUARD;
static uint32_t st_cap;

static void setup(Ring *r, uint32_t cap, uint32_t start)
{
    memset(region, CANARY, sizeof region);
    st_cap = cap;
    if (ring_init(r, st, cap) != 0) { r->cap = 0; return; }
    r->head = r->tail = start;
}

static int guards_ok(void)
{
    size_t i;
    for (i = 0; i < sizeof region; i++) {
        if (i >= GUARD && i < GUARD + st_cap) continue;
        if (region[i] != CANARY) return 0;
    }
    return 1;
}

static void t_basic(void)
{
    Ring r;
    char out[16] = {0};
    setup(&r, 8, 0);
    CHECK_INT(r.cap, 8);
    CHECK_UINT(ring_write(&r, "abcdef", 6), 6);
    CHECK_UINT(ring_len(&r), 6);
    CHECK_UINT(ring_read(&r, out, 4), 4);
    CHECK_MEM(out, "abcd", 4);
    CHECK_UINT(ring_len(&r), 2);
    out[2] = 0;
    CHECK_UINT(ring_read(&r, out, 16), 2);
    CHECK_STR(out, "ef");
}

static void t_example(void)
{
    Ring r;
    char out[16] = {0};
    setup(&r, 8, 0);
    ring_write(&r, "abcdef", 6);
    ring_read(&r, out, 4);
    CHECK_UINT(ring_write(&r, "0123456789", 10), 6);
    CHECK_UINT(ring_len(&r), 8);
    CHECK_UINT(ring_write_overwrite(&r, "XYZ", 3), 3);
    CHECK_UINT(ring_peek(&r, out, 100), 8);
    out[8] = 0;
    CHECK_STR(out, "12345XYZ");
    CHECK_UINT(ring_len(&r), 8);
    CHECK(guards_ok());
}

static void t_wrap_example(void)
{
    Ring r;
    char out[8] = {0};
    setup(&r, 8, 0xfffffffeu);
    CHECK_UINT(ring_write(&r, "hi!", 3), 3);
    CHECK_MSG(st[6] == 'h' && st[7] == 'i' && st[0] == '!',
              "byte k must be stored at buf[k & (cap - 1)]");
    CHECK_UINT(r.head, 1);
    CHECK_UINT(ring_len(&r), 3);
    CHECK_UINT(ring_read(&r, out, 8), 3);
    out[3] = 0;
    CHECK_STR(out, "hi!");
}

static void t_bad_cap(void)
{
    Ring r;
    r.cap = 77; r.head = 5; r.tail = 5; r.buf = NULL;
    CHECK(ring_init(&r, st, 0) == -1);
    CHECK(ring_init(&r, st, 6) == -1);
    CHECK(ring_init(&r, st, 12) == -1);
    CHECK(ring_init(&r, st, 0xc0000000u) == -1);
    CHECK(ring_init(&r, st, 0xffffffffu) == -1);
    CHECK_MSG(r.cap == 77 && r.head == 5 && r.buf == NULL, "failed init modified the ring");
    CHECK(ring_init(&r, st, 1) == 0);
    CHECK(ring_init(&r, st, 0x80000000u) == 0);
    CHECK_UINT(r.cap, 0x80000000u);
}

static void t_full(void)
{
    Ring r;
    uint8_t out[8];
    setup(&r, 4, 0);
    CHECK_UINT(ring_write(&r, "wxyz", 4), 4);
    CHECK_UINT(ring_write(&r, "q", 1), 0);
    CHECK_UINT(ring_read(&r, out, 1), 1);
    CHECK_UINT(ring_write(&r, "qr", 2), 1);
    CHECK_UINT(ring_read(&r, out, 8), 4);
    CHECK_MEM(out, "xyzq", 4);
    CHECK(guards_ok());
}

static void t_zero(void)
{
    Ring r;
    uint8_t out[4] = {9, 9, 9, 9};
    setup(&r, 4, 100);
    CHECK_UINT(ring_read(&r, out, 4), 0);
    CHECK_UINT(ring_peek(&r, out, 4), 0);
    CHECK_UINT(ring_write(&r, "ab", 0), 0);
    CHECK_UINT(ring_write_overwrite(&r, "ab", 0), 0);
    CHECK_UINT(ring_len(&r), 0);
    CHECK_UINT(r.head, 100);
    CHECK_MSG(out[0] == 9, "read from an empty ring wrote to dst");
}

static void t_counters_wrap(void)
{
    Ring r;
    uint8_t out[16];
    setup(&r, 16, 0xfffffff0u);
    CHECK_UINT(ring_write(&r, "0123456789", 10), 10);
    CHECK_UINT(ring_read(&r, out, 5), 5);
    CHECK_UINT(ring_write(&r, "abcdefghij", 10), 10);   /* head wraps, tail does not */
    CHECK_MSG(r.head < r.tail, "test setup: expected head to have wrapped");
    CHECK_UINT(ring_len(&r), 15);
    CHECK_UINT(ring_read(&r, out, 16), 15);
    CHECK_MEM(out, "56789abcdefghij", 15);
    CHECK_UINT(ring_len(&r), 0);
    CHECK(guards_ok());
}

static void t_split_copy(void)
{
    Ring r;
    uint8_t out[8];
    setup(&r, 8, 5);
    CHECK_UINT(ring_write(&r, "ABCDEFG", 7), 7);
    CHECK_MSG(memcmp(st + 5, "ABC", 3) == 0 && memcmp(st, "DEFG", 4) == 0,
              "a write crossing the end of storage must continue at buf[0]");
    CHECK_UINT(ring_peek(&r, out, 7), 7);
    CHECK_MEM(out, "ABCDEFG", 7);
    CHECK(guards_ok());
}

static void t_overwrite_big(void)
{
    Ring r;
    uint8_t out[8];
    uint32_t h;
    setup(&r, 4, 0xfffffffdu);
    ring_write(&r, "ab", 2);
    h = r.head;
    CHECK_UINT(ring_write_overwrite(&r, "0123456789", 10), 2);
    CHECK_UINT(r.head, h + 10);
    CHECK_UINT(ring_len(&r), 4);
    CHECK_UINT(ring_read(&r, out, 8), 4);
    CHECK_MEM(out, "6789", 4);
    CHECK_UINT(ring_write_overwrite(&r, "wxyz", 4), 0);
    CHECK_UINT(ring_write_overwrite(&r, "WXYZ", 4), 4);
    CHECK_UINT(ring_read(&r, out, 8), 4);
    CHECK_MEM(out, "WXYZ", 4);
    CHECK(guards_ok());
}

static void t_overwrite_partial(void)
{
    Ring r;
    uint8_t out[8];
    setup(&r, 8, 0xfffffffau);
    ring_write(&r, "abcdef", 6);
    CHECK_UINT(ring_write_overwrite(&r, "12", 2), 0);
    CHECK_UINT(ring_write_overwrite(&r, "345", 3), 3);
    CHECK_UINT(ring_len(&r), 8);
    CHECK_UINT(ring_read(&r, out, 8), 8);
    CHECK_MEM(out, "def12345", 8);
}

static void t_cap_one(void)
{
    Ring r;
    uint8_t out[2];
    setup(&r, 1, 0xffffffffu);
    CHECK_UINT(ring_write(&r, "xy", 2), 1);
    CHECK_UINT(ring_write_overwrite(&r, "pq", 2), 1);
    CHECK_UINT(ring_read(&r, out, 2), 1);
    CHECK(out[0] == 'q');
    CHECK(guards_ok());
}

/* Random operations against a simple model queue, starting near the wrap. */
static void t_random(void)
{
    static uint8_t model[1 << 16];
    uint32_t mh = 0, mt = 0; /* model positions (no wrap: plenty of room) */
    Ring r;
    uint8_t tmp[300], out[300];
    uint32_t s = 99, step;
    setup(&r, 256, 0xffffff00u);
    for (step = 0; step < 2000; step++) {
        uint32_t op, n, i, got, len = mh - mt;
        s = s * 1664525u + 1013904223u;
        op = (s >> 24) % 4;
        n = (s >> 8) % 300;
        for (i = 0; i < n; i++) tmp[i] = (uint8_t)(step * 7 + i);
        if (mh + n >= sizeof model) break;
        if (op == 0) {
            uint32_t want = n < 256 - len ? n : 256 - len;
            got = ring_write(&r, tmp, n);
            CHECK_MSG(got == want, "step %u: write returned %u, want %u", (unsigned)step, (unsigned)got, (unsigned)want);
            memcpy(model + mh, tmp, got); mh += got;
        } else if (op == 1) {
            uint32_t drop = n >= 256 ? len : (n > 256 - len ? n - (256 - len) : 0);
            got = ring_write_overwrite(&r, tmp, n);
            CHECK_MSG(got == drop, "step %u: overwrite returned %u, want %u", (unsigned)step, (unsigned)got, (unsigned)drop);
            memcpy(model + mh, tmp, n); mh += n;
            if (mh - mt > 256) mt = mh - 256;
        } else {
            uint32_t want = n < len ? n : len;
            got = op == 2 ? ring_read(&r, out, n) : ring_peek(&r, out, n);
            CHECK_MSG(got == want, "step %u: read/peek returned %u, want %u", (unsigned)step, (unsigned)got, (unsigned)want);
            CHECK_MSG(memcmp(out, model + mt, got) == 0, "step %u: wrong bytes read", (unsigned)step);
            if (op == 2) mt += got;
        }
        CHECK_MSG(ring_len(&r) == mh - mt, "step %u: len %u, want %u", (unsigned)step, (unsigned)ring_len(&r), (unsigned)(mh - mt));
    }
    CHECK_MSG(guards_ok(), "wrote outside the storage");
}

TESTS {
    VISIBLE("write then read", t_basic),
    VISIBLE("example from the statement", t_example),
    VISIBLE("counters about to wrap", t_wrap_example),
    HIDDEN("capacity must be a power of two", t_bad_cap),
    HIDDEN("full ring: partial and refused writes", t_full),
    HIDDEN("zero-length operations and empty ring", t_zero),
    HIDDEN("head wraps past UINT32_MAX while tail has not", t_counters_wrap),
    HIDDEN("write crossing the end of storage", t_split_copy),
    HIDDEN("overwrite with n larger than capacity", t_overwrite_big),
    HIDDEN("overwrite drops exactly the oldest bytes", t_overwrite_partial),
    HIDDEN("capacity 1", t_cap_one),
    HIDDEN("random operations near the counter wrap", t_random),
} END_TESTS
