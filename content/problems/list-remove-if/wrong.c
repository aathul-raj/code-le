/* Bug: advances pp after every node, even after unlinking one. The node
   that slid into *pp is never examined, so a match directly after another
   match survives. */
#include <stdbool.h>
#include <stddef.h>
#include "problem.h"

size_t list_remove_if(struct node **head,
                      bool (*pred)(const struct node *n, void *ctx), void *ctx)
{
    struct node **pp = head;
    size_t removed = 0;

    while (*pp) {
        if (pred(*pp, ctx)) {
            *pp = (*pp)->next;
            removed++;
            if (!*pp)
                break;
        }
        pp = &(*pp)->next;
    }
    return removed;
}

void list_reverse(struct node **head)
{
    struct node *prev = NULL, *cur = *head;

    while (cur) {
        struct node *next = cur->next;
        cur->next = prev;
        prev = cur;
        cur = next;
    }
    *head = prev;
}
