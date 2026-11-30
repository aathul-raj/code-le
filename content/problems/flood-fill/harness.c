#include "test.h"

size_t flood_fill(char *grid, int w, int h, int x, int y, char fill);

#define MAXCELLS (1000 * 1000)
#define GUARD 16
#define CANARY '\x5a'
/* Big buffers live on the heap: large static arrays make the wasm build slow. */
static char *area, *g, *want, *big;
static int *queue;

static void alloc_all(void)
{
    if (area) return;
    area = malloc(MAXCELLS + 2 * GUARD);
    g = area + GUARD;
    want = malloc(MAXCELLS);
    big = malloc(MAXCELLS);
    queue = malloc(MAXCELLS * sizeof *queue);
}

static void load(const char *rows, int w, int h)
{
    alloc_all();
    memset(area, CANARY, MAXCELLS + 2 * GUARD);
    memcpy(g, rows, (size_t)w * (size_t)h);
}

static int guards_ok(int w, int h)
{
    size_t i, n = (size_t)w * (size_t)h;
    for (i = 0; i < GUARD; i++)
        if (area[i] != CANARY || g[n + i] != CANARY) return 0;
    return 1;
}

/* Reference: breadth-first fill on `want`, using a queue of cell indices. */
static size_t ref_fill(char *c, int w, int h, int x, int y, char fill)
{
    size_t head = 0, tail = 0, changed = 0;
    char old;
    if (w <= 0 || h <= 0 || x < 0 || y < 0 || x >= w || y >= h) return 0;
    old = c[y * w + x];
    if (old == fill) return 0;
    c[y * w + x] = fill;
    queue[tail++] = y * w + x;
    while (head < tail) {
        int i = queue[head++], cx = i % w, cy = i / w;
        changed++;
        if (cx > 0 && c[i - 1] == old) { c[i - 1] = fill; queue[tail++] = i - 1; }
        if (cx < w - 1 && c[i + 1] == old) { c[i + 1] = fill; queue[tail++] = i + 1; }
        if (cy > 0 && c[i - w] == old) { c[i - w] = fill; queue[tail++] = i - w; }
        if (cy < h - 1 && c[i + w] == old) { c[i + w] = fill; queue[tail++] = i + w; }
    }
    return changed;
}

/* Fill grid `rows` (w*h chars, no separators) and compare with the reference. */
#define EXPECT_FILL(rows, w, h, x, y, fill)                                     \
    do {                                                                        \
        size_t n_ = (size_t)(w) * (size_t)(h), got_, ref_, i_;                  \
        load(rows, w, h);                                                       \
        memcpy(want, rows, n_);                                                 \
        ref_ = ref_fill(want, w, h, x, y, fill);                                \
        got_ = flood_fill(g, w, h, x, y, fill);                                 \
        CHECK_MSG(guards_ok(w, h), "wrote outside the grid");                   \
        for (i_ = 0; i_ < n_; i_++)                                             \
            CHECK_MSG(g[i_] == want[i_], "cell (%d, %d) is '%c', want '%c'",    \
                      (int)(i_ % (size_t)(w)), (int)(i_ / (size_t)(w)), g[i_], want[i_]); \
        CHECK_MSG(got_ == ref_, "returned %zu, want %zu", got_, ref_);          \
    } while (0)

static void t_example(void)
{
    static const char rows[] =
        "..#..."
        ".##.#."
        "#...#."
        "....##";
    EXPECT_FILL(rows, 6, 4, 0, 0, 'o');
    CHECK_MSG(memcmp(g, "oo#..." "o##.#." "#...#." "....##", 24) == 0, "wrong region filled");
}

static void t_example_inner(void)
{
    static const char rows[] =
        "..#..."
        ".##.#."
        "#...#."
        "....##";
    EXPECT_FILL(rows, 6, 4, 3, 2, 'o');
    CHECK_MSG(memcmp(g, "..#ooo" ".##o#o" "#ooo#o" "oooo##", 24) == 0, "wrong region filled");
}

static void t_diagonal(void)
{
    static const char rows[] =
        "a.a"
        ".a."
        "a.a";
    EXPECT_FILL(rows, 3, 3, 1, 1, 'z');
}

static void t_same_color(void)
{
    (void)codele_quote; /* test.h helper unused by this harness */
    static const char rows[] = "xxxx" "xxxx";
    EXPECT_FILL(rows, 4, 2, 2, 1, 'x');
}

static void t_out_of_range(void)
{
    static const char rows[] = "abc" "def";
    EXPECT_FILL(rows, 3, 2, -1, 0, '#');
    EXPECT_FILL(rows, 3, 2, 3, 0, '#');
    EXPECT_FILL(rows, 3, 2, 0, 2, '#');
    EXPECT_FILL(rows, 3, 2, 0, -5, '#');
    CHECK_INT(flood_fill(g, 0, 5, 0, 0, '#'), 0);
    CHECK_INT(flood_fill(g, 5, 0, 0, 0, '#'), 0);
}

static void t_single(void)
{
    EXPECT_FILL("q", 1, 1, 0, 0, 'r');
}

static void t_row(void)
{
    EXPECT_FILL("aaaabaaaa", 9, 1, 8, 0, 'c');
}

static void t_column(void)
{
    EXPECT_FILL("aaaabaaaa", 1, 9, 0, 2, 'c');
}

static void t_fill_matches_neighbour(void)
{
    /* Filling with a colour used elsewhere must not leak into it. */
    static const char rows[] =
        "aab"
        "abb"
        "bba";
    EXPECT_FILL(rows, 3, 3, 0, 0, 'b');
}


static void t_full_grid(void)
{
    alloc_all();
    memset(big, '.', MAXCELLS);
    EXPECT_FILL(big, 1000, 1000, 500, 500, '#');
}

static void t_serpentine(void)
{
    /* A single one-cell-wide corridor that snakes through every row: the
       region is one path about 500000 cells long. */
    int x, y, w = 1000, h = 1000;
    alloc_all();
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            char c = '.';
            if (y % 2 == 1) {
                c = '#';
                if ((y / 2) % 2 == 0 && x == w - 1) c = '.';
                if ((y / 2) % 2 == 1 && x == 0) c = '.';
            }
            big[y * w + x] = c;
        }
    EXPECT_FILL(big, w, h, 0, 0, '~');
}

static uint32_t rng = 2024;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

static void t_random(void)
{
    int i, w = 700, h = 900, n = w * h;
    alloc_all();
    for (i = 0; i < n; i++) big[i] = rnd() % 100 < 35 ? '#' : ' ';
    big[0] = ' ';
    EXPECT_FILL(big, w, h, 0, 0, '*');
    EXPECT_FILL(big, w, h, w - 1, h - 1, '#');
}

TESTS {
    VISIBLE("outer region of the example", t_example),
    VISIBLE("inner region of the example", t_example_inner),
    VISIBLE("diagonal cells are not connected", t_diagonal),
    HIDDEN("fill equals the region's own char", t_same_color),
    HIDDEN("start outside the grid, or empty grid", t_out_of_range),
    HIDDEN("1x1 grid", t_single),
    HIDDEN("single row", t_row),
    HIDDEN("single column", t_column),
    HIDDEN("fill char also used by a neighbouring region", t_fill_matches_neighbour),
    HIDDEN("1000x1000 grid of one char", t_full_grid),
    HIDDEN("1000x1000 snake corridor (very deep)", t_serpentine),
    HIDDEN("random 700x900 grid", t_random),
} END_TESTS
