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

/* Unsigned subtraction is mod 2^32, so this is right even after head has
   wrapped past UINT32_MAX and tail has not. Never compare head < tail. */
uint32_t ring_len(const Ring *r)
{
    return r->head - r->tail;
}

/* Copy n bytes into the ring starting at stream position pos. The run may
   cross the end of storage, so split it into at most two memcpys. */
static void put(Ring *r, uint32_t pos, const uint8_t *src, uint32_t n)
{
    uint32_t i = pos & (r->cap - 1);
    uint32_t first = r->cap - i < n ? r->cap - i : n;
    memcpy(r->buf + i, src, first);
    memcpy(r->buf, src + first, n - first);
}

static void get(const Ring *r, uint32_t pos, uint8_t *dst, uint32_t n)
{
    uint32_t i = pos & (r->cap - 1);
    uint32_t first = r->cap - i < n ? r->cap - i : n;
    memcpy(dst, r->buf + i, first);
    memcpy(dst + first, r->buf, n - first);
}

uint32_t ring_write(Ring *r, const void *src, uint32_t n)
{
    uint32_t space = r->cap - ring_len(r);
    if (n > space)
        n = space;
    put(r, r->head, src, n);
    r->head += n;
    return n;
}

uint32_t ring_write_overwrite(Ring *r, const void *src, uint32_t n)
{
    const uint8_t *s = src;
    uint32_t len = ring_len(r), dropped;

    if (n >= r->cap) {
        /* Everything old goes, and only the tail end of src survives. Keep
           the counters honest: head moves by n, the kept bytes are the
           stream positions head+n-cap .. head+n-1. */
        dropped = len;
        put(r, r->head + (n - r->cap), s + (n - r->cap), r->cap);
        r->head += n;
        r->tail = r->head - r->cap;
        return dropped;
    }
    dropped = n > r->cap - len ? n - (r->cap - len) : 0;
    r->tail += dropped;
    put(r, r->head, s, n);
    r->head += n;
    return dropped;
}

uint32_t ring_peek(const Ring *r, void *dst, uint32_t n)
{
    uint32_t len = ring_len(r);
    if (n > len)
        n = len;
    get(r, r->tail, dst, n);
    return n;
}

uint32_t ring_read(Ring *r, void *dst, uint32_t n)
{
    n = ring_peek(r, dst, n);
    r->tail += n;
    return n;
}
