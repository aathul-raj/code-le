#include <stddef.h>
#include <stdint.h>
#include "problem.h"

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
    (void)pos; (void)node;
}

void list_remove(struct list_node *node)
{
    (void)node;
}

void list_splice(struct list_node *dst, struct list_node *src)
{
    (void)dst; (void)src;
}

void list_for_each(struct list_node *head,
                   void (*fn)(struct list_node *node, void *ctx), void *ctx)
{
    (void)head; (void)fn; (void)ctx;
}

int64_t item_sum(const struct list_node *head)
{
    (void)head;
    return 0;
}
