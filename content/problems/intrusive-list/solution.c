#include <stddef.h>
#include <stdint.h>
#include "problem.h"

/* Step back from a member to the struct that contains it. */
#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

void list_init(struct list_node *head)
{
    head->prev = head->next = head;
}

int list_empty(const struct list_node *head)
{
    return head->next == head;
}

void list_insert_after(struct list_node *pos, struct list_node *node)
{
    struct list_node *next = pos->next;
    node->prev = pos;
    node->next = next;
    next->prev = node;
    pos->next = node;
}

void list_remove(struct list_node *node)
{
    /* On a self-linked node these two writes are no-ops. */
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->prev = node->next = node;
}

void list_splice(struct list_node *dst, struct list_node *src)
{
    struct list_node *first = src->next, *last = src->prev;

    if (first == src)
        return;
    /* Hook the src chain between dst's last element and dst itself. */
    first->prev = dst->prev;
    dst->prev->next = first;
    last->next = dst;
    dst->prev = last;
    list_init(src);
}

void list_for_each(struct list_node *head,
                   void (*fn)(struct list_node *node, void *ctx), void *ctx)
{
    struct list_node *n, *next;

    /* Read next *before* the callback: fn may unlink n or move it. */
    for (n = head->next; n != head; n = next) {
        next = n->next;
        fn(n, ctx);
    }
}

int64_t item_sum(const struct list_node *head)
{
    const struct list_node *n;
    int64_t sum = 0;

    for (n = head->next; n != head; n = n->next)
        sum += container_of(n, const struct item, link)->value;
    return sum;
}
