#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "problem.h"

void vec_init(IntVec *v, const Allocator *a)
{
    v->data = NULL;
    v->len = v->cap = 0;
    v->alloc = a;
}

int vec_push(IntVec *v, int x)
{
    (void)v; (void)x;
    return -1;
}

int vec_pop(IntVec *v, int *out)
{
    (void)v; (void)out;
    return -1;
}

int vec_insert_at(IntVec *v, size_t i, int x)
{
    (void)v; (void)i; (void)x;
    return -1;
}

int vec_remove_at(IntVec *v, size_t i, int *out)
{
    (void)v; (void)i; (void)out;
    return -1;
}

void vec_free(IntVec *v)
{
    (void)v;
}
