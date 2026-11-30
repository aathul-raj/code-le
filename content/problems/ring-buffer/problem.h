#ifndef RING_H
#define RING_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t *buf;   /* caller's storage, cap bytes */
    uint32_t cap;   /* a power of two */
    uint32_t head;  /* free-running: total bytes ever written */
    uint32_t tail;  /* free-running: total bytes ever consumed or dropped */
} Ring;

int      ring_init(Ring *r, uint8_t *storage, uint32_t cap);
uint32_t ring_len(const Ring *r);
uint32_t ring_write(Ring *r, const void *src, uint32_t n);
uint32_t ring_write_overwrite(Ring *r, const void *src, uint32_t n);
uint32_t ring_read(Ring *r, void *dst, uint32_t n);
uint32_t ring_peek(const Ring *r, void *dst, uint32_t n);

#endif
