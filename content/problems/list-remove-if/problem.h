#ifndef SLIST_H
#define SLIST_H
#include <stdbool.h>
#include <stddef.h>

struct node {
    int value;
    struct node *next;
};

size_t list_remove_if(struct node **head,
                      bool (*pred)(const struct node *n, void *ctx), void *ctx);
void   list_reverse(struct node **head);

#endif
