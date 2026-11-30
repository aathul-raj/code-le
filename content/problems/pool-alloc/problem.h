#ifndef POOL_H
#define POOL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define POOL_MAX_BLOCKS 256

typedef struct {
    unsigned char *base;      /* first block */
    size_t stride;            /* bytes from one block to the next */
    size_t nblocks;
    void *free_list;          /* first free block, or NULL */
    size_t in_use;            /* blocks currently allocated */
    size_t invalid_frees;     /* debug counter, see pool_free */
    unsigned char live[POOL_MAX_BLOCKS];  /* live[i] = 1 if block i is allocated */
} Pool;

size_t pool_init(Pool *p, void *buf, size_t buf_size, size_t block_size);
void  *pool_alloc(Pool *p);
void   pool_free(Pool *p, void *ptr);
bool   pool_owns(const Pool *p, const void *ptr);

#endif
