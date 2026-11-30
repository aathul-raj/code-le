#ifndef BINARY_HEAP_H
#define BINARY_HEAP_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct pq_item {
    int32_t prio;
    int32_t value;
};

/* A binary min-heap stored in a caller-provided array. */
struct pq {
    struct pq_item *a; /* a[0] .. a[len - 1] hold the heap */
    size_t len;        /* items in the heap */
    size_t cap;        /* slots available in a */
};

void pq_heapify(struct pq *q, struct pq_item *items, size_t n, size_t cap);
bool pq_push(struct pq *q, int32_t prio, int32_t value);
bool pq_peek(const struct pq *q, struct pq_item *out);
bool pq_pop(struct pq *q, struct pq_item *out);

#endif
