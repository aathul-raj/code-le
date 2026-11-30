#include "problem.h"

static void swap(struct pq_item *x, struct pq_item *y)
{
    struct pq_item t = *x;
    *x = *y;
    *y = t;
}

/* Move a[i] down until both children are >= it. */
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

/* Bottom-up construction: leaves are already heaps, so sift down every
   internal node from the last one to the root. Most nodes are near the
   bottom and move only a little, which makes the total O(n). */
void pq_heapify(struct pq *q, struct pq_item *items, size_t n, size_t cap)
{
    size_t i;
    q->a = items;
    q->len = n;
    q->cap = cap;
    for (i = n / 2; i-- > 0;) /* counts n/2 - 1 down to 0 without size_t underflow */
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
    while (i > 0 && q->a[(i - 1) / 2].prio > q->a[i].prio) { /* sift up */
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
