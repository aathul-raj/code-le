#include <stdbool.h>
#include <stddef.h>
#include "problem.h"

size_t list_remove_if(struct node **head,
                      bool (*pred)(const struct node *n, void *ctx), void *ctx)
{
    /* pp is "the link that points at the current node": first head itself,
       then some node's next field. Unlinking is the same assignment either
       way, so the head needs no special case. */
    struct node **pp = head;
    size_t removed = 0;

    while (*pp) {
        struct node *n = *pp;
        if (pred(n, ctx)) {
            *pp = n->next;      /* unlink; stay put to examine the new *pp */
            removed++;
        } else {
            pp = &n->next;      /* keep n; move on to its link */
        }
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
