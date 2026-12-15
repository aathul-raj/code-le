#ifndef EXPR_TREE_H
#define EXPR_TREE_H

#include <stddef.h>

/* malloc and free with a checker attached: the tests can make any mem_alloc
   call fail, and they track every live block. Use these, not malloc/free. */
void *mem_alloc(size_t size);
void  mem_free(void *p);

enum expr_kind { EXPR_NUM, EXPR_NEG, EXPR_ADD, EXPR_SUB, EXPR_MUL, EXPR_DIV };

struct expr {
    enum expr_kind kind;                        /* says which member of u is valid */
    union {
        int num;                                /* EXPR_NUM */
        struct expr *arg;                       /* EXPR_NEG */
        struct { struct expr *l, *r; } bin;     /* EXPR_ADD .. EXPR_DIV */
    } u;
};

int          expr_eval(const struct expr *e, int *out);
size_t       expr_count(const struct expr *e);
struct expr *expr_clone(const struct expr *e);
void         expr_free(struct expr *e);

#endif
