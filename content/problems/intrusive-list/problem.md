---
title: intrusive_list
summary: a circular doubly linked list embedded in its elements, with container_of
kind: fn
introduces: [intrusive]
reviews: [linked-lists, layout, function-pointers, structs]
rating: 2150
minutes: 25
refs: [offsetof, pointers]
reading:
  - { title: "The Linux kernel's list.h, explained (Kernel Newbies FAQ)", url: "https://kernelnewbies.org/FAQ/LinkedLists" }
takeaway: "An intrusive container embeds its links inside the elements, so membership costs no allocation; container_of steps back from a member to its enclosing struct by subtracting offsetof."
---

## SYNOPSIS

```c
#include "problem.h"

struct list_node {
    struct list_node *prev, *next;
};

struct item {
    int key;
    struct list_node link;     /* not the first member */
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
```

## DESCRIPTION

An **intrusive** list doesn't allocate. Each element embeds a
`struct list_node`, and the list links those nodes together. A list is
represented by a **head** node (a sentinel) that is not an element. The list
is circular: the last element's `next` is the head, and the head's `prev` is
the last element. An empty list is a head whose `prev` and `next` both point
to itself.

**list_init()** makes *head* an empty list.

**list_empty()** returns 1 if the list has no elements, else 0.

**list_insert_after()** links *node* (which is not in any list) immediately
after *pos*. *pos* may be the head (insert at the front) or any element.
Inserting after `head->prev` appends.

**list_remove()** unlinks *node* from whatever list it is in, then makes it
**self-linked** (`node->prev == node->next == node`). Removing a node that is
already self-linked changes nothing. Never pass a head.

**list_splice()** moves every element of the list *src* to the end of *dst*,
keeping their order, and leaves *src* empty (as after **list_init()**). If
*src* is empty, *dst* is unchanged. *dst* and *src* are different heads.

**list_for_each()** calls `fn(node, ctx)` once for each element, front to
back. **The callback may remove the node it was given**, and may then insert
that node into another list. It doesn't touch any other node of this list.
Every element present when the call starts is visited exactly once.

**item_sum()** treats every element of the list as the `link` member of a
`struct item` and returns the sum of their `value` fields. Since `link` is
not at offset 0, a `struct list_node *` is not a `struct item *`. Recover the
container with `offsetof` (a `container_of` macro).

## RETURN VALUE

**list_empty()** returns 1 or 0. **item_sum()** returns the sum (0 for an
empty list).

## EXAMPLES

```
list_init(&h);
list_insert_after(&h, &a.link);          h: a
list_insert_after(h.prev, &b.link);      h: a b
list_insert_after(&a.link, &c.link);     h: a c b
list_remove(&c.link);                    h: a b     c.link self-linked
item_sum(&h)                             a.value + b.value

h1: a b   h2: x y
list_splice(&h1, &h2);                   h1: a b x y   h2: empty
```

## CONSTRAINTS

- No allocation. Every operation except **list_for_each()** and
  **item_sum()** is O(1).
- After each operation every reachable node must satisfy
  `n->next->prev == n` and `n->prev->next == n`. The tests walk both
  directions.
