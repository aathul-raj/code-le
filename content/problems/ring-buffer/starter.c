#include <stdint.h>
#include <string.h>
#include "problem.h"

int ring_init(Ring *r, uint8_t *storage, uint32_t cap)
{
    (void)r; (void)storage; (void)cap;
    return -1;
}

uint32_t ring_len(const Ring *r)
{
    return r->head - r->tail;
}

uint32_t ring_write(Ring *r, const void *src, uint32_t n)
{
    (void)r; (void)src; (void)n;
    return 0;
}

uint32_t ring_write_overwrite(Ring *r, const void *src, uint32_t n)
{
    (void)r; (void)src; (void)n;
    return 0;
}

uint32_t ring_read(Ring *r, void *dst, uint32_t n)
{
    (void)r; (void)dst; (void)n;
    return 0;
}

uint32_t ring_peek(const Ring *r, void *dst, uint32_t n)
{
    (void)r; (void)dst; (void)n;
    return 0;
}
