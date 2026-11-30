#include "problem.h"

void pq_heapify(struct pq *q, struct pq_item *items, size_t n, size_t cap)
{
    /* your code here */
    q->a = items;
    q->len = n;
    q->cap = cap;
}

bool pq_push(struct pq *q, int32_t prio, int32_t value)
{
    /* your code here */
    (void)q; (void)prio; (void)value;
    return false;
}

bool pq_peek(const struct pq *q, struct pq_item *out)
{
    /* your code here */
    (void)q; (void)out;
    return false;
}

bool pq_pop(struct pq *q, struct pq_item *out)
{
    /* your code here */
    (void)q; (void)out;
    return false;
}
