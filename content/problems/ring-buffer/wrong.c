/* Bug: reads loop "while tail < head". That is fine until head wraps past
   UINT32_MAX while tail has not: then head < tail and the ring looks empty. */
#include <stdint.h>
#include <string.h>
#include "problem.h"

int ring_init(Ring *r, uint8_t *storage, uint32_t cap)
{
    if (cap == 0 || (cap & (cap - 1)) != 0)
        return -1;
    r->buf = storage;
    r->cap = cap;
    r->head = r->tail = 0;
    return 0;
}

uint32_t ring_len(const Ring *r)
{
    return r->head - r->tail;
}

uint32_t ring_write(Ring *r, const void *src, uint32_t n)
{
    const uint8_t *s = src;
    uint32_t i;
    for (i = 0; i < n && r->head - r->tail < r->cap; i++)
        r->buf[r->head++ & (r->cap - 1)] = s[i];
    return i;
}

uint32_t ring_write_overwrite(Ring *r, const void *src, uint32_t n)
{
    const uint8_t *s = src;
    uint32_t i, dropped = 0, old = r->head - r->tail;
    for (i = 0; i < n; i++) {
        if (r->head - r->tail == r->cap) {
            r->tail++;
            if (dropped < old) dropped++;
        }
        r->buf[r->head++ & (r->cap - 1)] = s[i];
    }
    return dropped;
}

uint32_t ring_peek(const Ring *r, void *dst, uint32_t n)
{
    uint8_t *d = dst;
    uint32_t i, t = r->tail;
    for (i = 0; i < n && t < r->head; i++, t++)
        d[i] = r->buf[t & (r->cap - 1)];
    return i;
}

uint32_t ring_read(Ring *r, void *dst, uint32_t n)
{
    uint8_t *d = dst;
    uint32_t i;
    for (i = 0; i < n && r->tail < r->head; i++)
        d[i] = r->buf[r->tail++ & (r->cap - 1)];
    return i;
}
