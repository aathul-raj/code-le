/* Leaks the copied left subtree when copying the right one fails. */
#include <limits.h>
#include "problem.h"

int expr_eval(const struct expr *e, int *out)
{
    int a, b;
    long long r;

    switch (e->kind) {
    case EXPR_NUM:
        *out = e->u.num;
        return 0;
    case EXPR_NEG:
        if (expr_eval(e->u.arg, &a) != 0)
            return -1;
        r = -(long long)a;
        break;
    default:
        if (expr_eval(e->u.bin.l, &a) != 0 || expr_eval(e->u.bin.r, &b) != 0)
            return -1;
        switch (e->kind) {
        case EXPR_ADD: r = (long long)a + b; break;
        case EXPR_SUB: r = (long long)a - b; break;
        case EXPR_MUL: r = (long long)a * b; break;
        default:
            if (b == 0)
                return -1;
            r = (long long)a / b;      /* INT_MIN / -1 is fine in long long */
            break;
        }
    }
    if (r < INT_MIN || r > INT_MAX)
        return -1;
    *out = (int)r;
    return 0;
}

size_t expr_count(const struct expr *e)
{
    switch (e->kind) {
    case EXPR_NUM: return 1;
    case EXPR_NEG: return 1 + expr_count(e->u.arg);
    default:       return 1 + expr_count(e->u.bin.l) + expr_count(e->u.bin.r);
    }
}

struct expr *expr_clone(const struct expr *e)
{
    struct expr *c = mem_alloc(sizeof *c);
    if (c == NULL)
        return NULL;
    *c = *e;                           /* kind, and num if it's a number */
    switch (e->kind) {
    case EXPR_NUM:
        break;
    case EXPR_NEG:
        c->u.arg = expr_clone(e->u.arg);
        if (c->u.arg == NULL)
            goto fail;
        break;
    default:
        c->u.bin.l = expr_clone(e->u.bin.l);
        if (c->u.bin.l == NULL)
            goto fail;
        c->u.bin.r = expr_clone(e->u.bin.r);
        if (c->u.bin.r == NULL)
            goto fail;
        break;
    }
    return c;

fail:
    mem_free(c);
    return NULL;
}

void expr_free(struct expr *e)
{
    if (e == NULL)
        return;
    switch (e->kind) {
    case EXPR_NUM:
        break;
    case EXPR_NEG:
        expr_free(e->u.arg);
        break;
    default:
        expr_free(e->u.bin.l);
        expr_free(e->u.bin.r);
        break;
    }
    mem_free(e);                       /* children first, then the node */
}
