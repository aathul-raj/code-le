#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "problem.h"

size_t pool_init(Pool *p, void *buf, size_t buf_size, size_t block_size)
{
    (void)buf; (void)buf_size; (void)block_size;
    memset(p, 0, sizeof *p);
    return 0;
}

void *pool_alloc(Pool *p)
{
    (void)p;
    return NULL;
}

void pool_free(Pool *p, void *ptr)
{
    (void)p; (void)ptr;
}

bool pool_owns(const Pool *p, const void *ptr)
{
    (void)p; (void)ptr;
    return false;
}
