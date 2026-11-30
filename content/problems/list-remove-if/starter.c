#include <stdbool.h>
#include <stddef.h>
#include "problem.h"

size_t list_remove_if(struct node **head,
                      bool (*pred)(const struct node *n, void *ctx), void *ctx)
{
    /* your code here */
    (void)head; (void)pred; (void)ctx;
    return 0;
}

void list_reverse(struct node **head)
{
    (void)head;
}
