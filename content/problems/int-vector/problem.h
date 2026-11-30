#ifndef INTVEC_H
#define INTVEC_H
#include <stddef.h>

typedef struct {
    void *(*realloc_fn)(void *ctx, void *ptr, size_t size);
    void  (*free_fn)(void *ctx, void *ptr);
    void  *ctx;
} Allocator;

typedef struct {
    int *data;
    size_t len;
    size_t cap;
    const Allocator *alloc;
} IntVec;

void vec_init(IntVec *v, const Allocator *a);
int  vec_push(IntVec *v, int x);
int  vec_pop(IntVec *v, int *out);
int  vec_insert_at(IntVec *v, size_t i, int x);
int  vec_remove_at(IntVec *v, size_t i, int *out);
void vec_free(IntVec *v);

#endif
