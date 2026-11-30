/* Bug: heapify sifts down from the root towards the leaves. A node is then
   sifted before its subtrees are heaps, so small items deep in the array
   never rise far enough. Push and pop are fine. */
#include "problem.h"

static void swap(struct pq_item *x, struct pq_item *y)
{
    struct pq_item t = *x;
    *x = *y;
    *y = t;
}

static void sift_down(struct pq_item *a, size_t len, size_t i)
{
    for (;;) {
        size_t l = 2 * i + 1, r = l + 1, m = i;
        if (l < len && a[l].prio < a[m].prio) m = l;
        if (r < len && a[r].prio < a[m].prio) m = r;
        if (m == i)
            return;
        swap(&a[i], &a[m]);
        i = m;
    }
}

void pq_heapify(struct pq *q, struct pq_item *items, size_t n, size_t cap)
{
    size_t i;
    q->a = items;
    q->len = n;
    q->cap = cap;
    for (i = 0; i < n / 2; i++)
        sift_down(items, n, i);
}

bool pq_push(struct pq *q, int32_t prio, int32_t value)
{
    size_t i;
    if (q->len == q->cap)
        return false;
    i = q->len++;
    q->a[i].prio = prio;
    q->a[i].value = value;
    while (i > 0 && q->a[(i - 1) / 2].prio > q->a[i].prio) {
        swap(&q->a[i], &q->a[(i - 1) / 2]);
        i = (i - 1) / 2;
    }
    return true;
}

bool pq_peek(const struct pq *q, struct pq_item *out)
{
    if (q->len == 0)
        return false;
    *out = q->a[0];
    return true;
}

bool pq_pop(struct pq *q, struct pq_item *out)
{
    if (q->len == 0)
        return false;
    *out = q->a[0];
    q->a[0] = q->a[--q->len];
    sift_down(q->a, q->len, 0);
    return true;
}
