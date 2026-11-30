/* Bug: the classic p = realloc(p, n). When realloc fails it returns NULL
   but the old block is still allocated: the vector loses its data and the
   block leaks. */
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

/* Makes room for one more element. Touches v only once everything worked. */
static int reserve_one(IntVec *v)
{
    size_t ncap;
    int *nd;

    if (v->len < v->cap)
        return 0;
    if (v->cap == 0)
        ncap = 4;
    else if (v->cap > SIZE_MAX / 2 / sizeof(int))
        return -1;                       /* ncap * sizeof(int) would wrap */
    else
        ncap = v->cap * 2;

    (void)nd;
    v->data = v->alloc->realloc_fn(v->alloc->ctx, v->data, ncap * sizeof(int));
    if (v->data == NULL)
        return -1;
    v->cap = ncap;
    return 0;
}

int vec_push(IntVec *v, int x)
{
    if (reserve_one(v) != 0)
        return -1;
    v->data[v->len++] = x;
    return 0;
}

int vec_pop(IntVec *v, int *out)
{
    if (v->len == 0)
        return -1;
    *out = v->data[--v->len];
    return 0;
}

int vec_insert_at(IntVec *v, size_t i, int x)
{
    if (i > v->len || reserve_one(v) != 0)
        return -1;
    memmove(v->data + i + 1, v->data + i, (v->len - i) * sizeof(int));
    v->data[i] = x;
    v->len++;
    return 0;
}

int vec_remove_at(IntVec *v, size_t i, int *out)
{
    if (i >= v->len)
        return -1;
    if (out)
        *out = v->data[i];
    memmove(v->data + i, v->data + i + 1, (v->len - i - 1) * sizeof(int));
    v->len--;
    return 0;
}

void vec_free(IntVec *v)
{
    if (v->data)
        v->alloc->free_fn(v->alloc->ctx, v->data);
    v->data = NULL;
    v->len = v->cap = 0;
}
