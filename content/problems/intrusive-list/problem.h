#ifndef ILIST_H
#define ILIST_H
#include <stddef.h>
#include <stdint.h>

struct list_node {
    struct list_node *prev, *next;
};

/* An example payload type. Note that link is NOT the first member. */
struct item {
    int key;
    struct list_node link;
    int value;
};

void    list_init(struct list_node *head);
int     list_empty(const struct list_node *head);
void    list_insert_after(struct list_node *pos, struct list_node *node);
void    list_remove(struct list_node *node);
void    list_splice(struct list_node *dst, struct list_node *src);
void    list_for_each(struct list_node *head,
                      void (*fn)(struct list_node *node, void *ctx), void *ctx);
int64_t item_sum(const struct list_node *head);

#endif
