#include "test.h"
#include <limits.h>
#include "problem.h"

/* ---- a checking allocator ---- */
#define MAXB 4096
static struct { unsigned char *p; size_t n; } live[MAXB];
static int nlive, ncalls, fail_at = -1;
static const char *alloc_err;

void *mem_alloc(size_t size)
{
    unsigned char *p;
    int i;
    ncalls++;
    if (ncalls == fail_at) return NULL;
    p = malloc(size);
    if (!p) return NULL;
    memset(p, 0xcd, size);
    for (i = 0; i < MAXB; i++)
        if (!live[i].p) { live[i].p = p; live[i].n = size; nlive++; return p; }
    alloc_err = "too many live blocks";
    return p;
}

void mem_free(void *ptr)
{
    int i;
    if (!ptr) return;
    for (i = 0; i < MAXB; i++)
        if (live[i].p == ptr) {
            memset(live[i].p, 0xdd, live[i].n);
            free(live[i].p);
            live[i].p = NULL;
            nlive--;
            return;
        }
    if (!alloc_err) alloc_err = "mem_free of a pointer mem_alloc never returned (or freed twice)";
}

static int is_live(const void *ptr)
{
    int i;
    for (i = 0; i < MAXB; i++) if (live[i].p == ptr) return live[i].n == sizeof(struct expr);
    return 0;
}

/* ---- tree builders (they use mem_alloc too) ---- */
static struct expr *N(int v)
{
    struct expr *e = mem_alloc(sizeof *e);
    e->kind = EXPR_NUM;
    e->u.num = v;
    return e;
}
static struct expr *NEG(struct expr *a)
{
    struct expr *e = mem_alloc(sizeof *e);
    e->kind = EXPR_NEG;
    e->u.arg = a;
    return e;
}
static struct expr *B(enum expr_kind k, struct expr *l, struct expr *r)
{
    struct expr *e = mem_alloc(sizeof *e);
    e->kind = k;
    e->u.bin.l = l;
    e->u.bin.r = r;
    return e;
}
#define ADD(l, r) B(EXPR_ADD, l, r)
#define SUB(l, r) B(EXPR_SUB, l, r)
#define MUL(l, r) B(EXPR_MUL, l, r)
#define DIV(l, r) B(EXPR_DIV, l, r)

static void drop(struct expr *e) /* the harness's own free, independent of expr_free */
{
    if (!e) return;
    if (e->kind == EXPR_NEG) drop(e->u.arg);
    else if (e->kind != EXPR_NUM) { drop(e->u.bin.l); drop(e->u.bin.r); }
    mem_free(e);
}

/* Same shape and values; no node of b is a node of a. */
static int same(const struct expr *a, const struct expr *b, int line)
{
    if (a == b) { codele_fail(line, "the clone shares a node with the original"); return 0; }
    if (!is_live(b)) { codele_fail(line, "a clone node isn't a live mem_alloc block of sizeof(struct expr)"); return 0; }
    if (a->kind != b->kind) { codele_fail(line, "clone has kind %d where the original has %d", b->kind, a->kind); return 0; }
    if (a->kind == EXPR_NUM) {
        if (a->u.num != b->u.num) { codele_fail(line, "clone has %d where the original has %d", b->u.num, a->u.num); return 0; }
        return 1;
    }
    if (a->kind == EXPR_NEG) return same(a->u.arg, b->u.arg, line);
    return same(a->u.bin.l, b->u.bin.l, line) && same(a->u.bin.r, b->u.bin.r, line);
}

static int eval_is(struct expr *e, int want_rc, int want, int line)
{
    int v = 12345, rc = expr_eval(e, &v);
    drop(e);
    if (rc != want_rc) { codele_fail(line, "expr_eval returned %d, want %d", rc, want_rc); return 0; }
    if (rc == 0 && v != want) { codele_fail(line, "value %d, want %d", v, want); return 0; }
    if (rc != 0 && v != 12345) { codele_fail(line, "*out was changed on failure"); return 0; }
    return 1;
}
#define EVAL_OK(e, want) do { if (!eval_is((e), 0, (want), __LINE__)) return; } while (0)
#define EVAL_FAIL(e) do { if (!eval_is((e), -1, 0, __LINE__)) return; } while (0)

static void t_eval(void)
{
    EVAL_OK(MUL(ADD(N(1), N(2)), NEG(N(3))), -9);
    EVAL_OK(N(42), 42);
}
static void t_count(void)
{
    struct expr *e = MUL(ADD(N(1), N(2)), NEG(N(3)));
    CHECK_INT(expr_count(e), 6);
    drop(e);
    e = N(0);
    CHECK_INT(expr_count(e), 1);
    drop(e);
}
static void t_clone_free(void)
{
    struct expr *e = MUL(ADD(N(1), N(2)), NEG(N(3))), *c;
    int before = nlive;
    c = expr_clone(e);
    CHECK(c != NULL);
    if (!same(e, c, __LINE__)) return;
    CHECK_MSG(nlive == before + 6, "clone made %d blocks, want 6", nlive - before);
    expr_free(c);
    CHECK_MSG(!alloc_err, "%s", alloc_err);
    CHECK_MSG(nlive == before, "expr_free left %d block(s)", nlive - before);
    drop(e);
}
static void t_division(void)
{
    EVAL_OK(DIV(N(7), N(-2)), -3);
    EVAL_OK(DIV(N(-7), N(2)), -3);
    EVAL_OK(DIV(N(-7), N(-2)), 3);
    EVAL_OK(SUB(N(1), DIV(N(9), N(10))), 1);
}
static void t_div_zero(void)
{
    EVAL_FAIL(DIV(N(1), N(0)));
    EVAL_FAIL(MUL(DIV(N(1), N(0)), N(0)));
    EVAL_FAIL(ADD(N(5), DIV(N(1), SUB(N(3), N(3)))));
    EVAL_OK(DIV(N(0), N(5)), 0);
}
static void t_overflow(void)
{
    EVAL_FAIL(ADD(N(INT_MAX), N(1)));
    EVAL_FAIL(SUB(N(INT_MIN), N(1)));
    EVAL_FAIL(MUL(N(65536), N(65536)));
    EVAL_FAIL(NEG(N(INT_MIN)));
    EVAL_FAIL(DIV(N(INT_MIN), N(-1)));
    EVAL_FAIL(MUL(N(INT_MIN), N(-1)));
    EVAL_FAIL(SUB(N(0), N(INT_MIN)));
}
static void t_extremes_ok(void)
{
    EVAL_OK(MUL(N(INT_MAX), N(-1)), -INT_MAX);
    EVAL_OK(SUB(N(-1), N(INT_MAX)), INT_MIN);
    EVAL_OK(ADD(N(INT_MIN), N(INT_MAX)), -1);
    EVAL_OK(NEG(N(INT_MAX)), -INT_MAX);
    EVAL_OK(MUL(N(46340), N(46341)), 2147441940);
    EVAL_OK(DIV(N(INT_MIN), N(1)), INT_MIN);
}
static void t_intermediate(void)
{
    EVAL_FAIL(SUB(ADD(N(INT_MAX), N(1)), N(1)));
    EVAL_FAIL(MUL(N(0), ADD(N(INT_MAX), N(INT_MAX))));
    EVAL_FAIL(NEG(NEG(N(INT_MIN))));
}
static void t_clone_failures(void)
{
    struct expr *e = SUB(MUL(N(2), NEG(N(3))), DIV(ADD(N(4), N(5)), N(6)));
    int k, before = nlive, made = 0;
    for (k = 1; k <= 12; k++) {
        struct expr *c;
        fail_at = ncalls + k;
        c = expr_clone(e);
        fail_at = -1;
        CHECK_MSG(!alloc_err, "%s", alloc_err);
        if (c) {
            made = 1;
            if (!same(e, c, __LINE__)) return;
            expr_free(c);
            break;
        }
        CHECK_MSG(nlive == before, "allocation %d failed: %d node(s) leaked", k, nlive - before);
    }
    CHECK_MSG(made, "expr_clone never succeeded");
    CHECK_MSG(nlive == before, "leak after a successful clone and expr_free");
    drop(e);
}
static void t_free(void)
{
    struct expr *e = ADD(NEG(MUL(N(1), N(2))), DIV(NEG(N(3)), SUB(N(4), NEG(N(5)))));
    int before = nlive;
    CHECK_INT(expr_count(e), 12);
    expr_free(e);
    CHECK_MSG(!alloc_err, "%s", alloc_err);
    CHECK_MSG(nlive == before - 12, "expr_free released %d of 12 nodes", before - nlive);
    expr_free(NULL);
    CHECK_MSG(!alloc_err, "expr_free(NULL): %s", alloc_err);
}
static void t_deep(void)
{
    struct expr *e = N(1), *c;
    int i, v = 0;
    for (i = 0; i < 499; i++) e = (i % 2) ? NEG(e) : ADD(e, N(2));
    CHECK_INT(expr_count(e), 750);
    CHECK_INT(expr_eval(e, &v), 0);
    CHECK_INT(v, -1);
    c = expr_clone(e);
    CHECK(c != NULL);
    if (!same(e, c, __LINE__)) return;
    expr_free(c);
    expr_free(e);
    CHECK_MSG(nlive == 0 && !alloc_err, "deep tree: %d block(s) left", nlive);
}

TESTS {
    VISIBLE("evaluate (1 + 2) * -(3)", t_eval),
    VISIBLE("count nodes", t_count),
    VISIBLE("clone and free", t_clone_free),
    HIDDEN("division truncates toward zero", t_division),
    HIDDEN("division by zero anywhere", t_div_zero),
    HIDDEN("results outside int", t_overflow),
    HIDDEN("extreme results that fit", t_extremes_ok),
    HIDDEN("overflow in a subexpression", t_intermediate),
    HIDDEN("clone with every allocation failing in turn", t_clone_failures),
    HIDDEN("free every node", t_free),
    HIDDEN("a tree 500 levels deep", t_deep),
} END_TESTS
