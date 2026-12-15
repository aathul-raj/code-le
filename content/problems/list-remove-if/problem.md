---
title: list_remove_if
summary: remove matching nodes from a singly linked list with a pointer to a pointer
kind: fn
introduces: [linked-lists]
reviews: [ptr-to-ptr, structs, function-pointers]
rating: 1850
minutes: 20
refs: [pointers]
reading:
  - { title: "Linus Torvalds on good taste (the pointer-to-pointer list idiom), explained", url: "https://github.com/mkirchner/linked-list-good-taste" }
takeaway: "Track the link that points at the current node (a struct node **) rather than the previous node, and unlinking the head stops being a special case."
---

## SYNOPSIS

```c
#include "problem.h"

struct node {
    int value;
    struct node *next;
};

size_t list_remove_if(struct node **head,
                      bool (*pred)(const struct node *n, void *ctx), void *ctx);
void   list_reverse(struct node **head);
```

## DESCRIPTION

A list is a pointer to its first node (NULL when empty), and the last
node's `next` is NULL. Functions take the address of that pointer, so they
can change which node is first.

**list_remove_if()** unlinks every node for which `pred(node, ctx)` returns
true, keeping the remaining nodes in their original order, and returns how
many it removed. `pred` is called **exactly once per node, in list order**.
Removed nodes are not freed (the caller owns their memory), and their
`next` fields may be left as they are. *pred* never modifies the list.

**list_reverse()** reverses the list in place by relinking nodes, so
`*head` ends up pointing at the former last node.

## RETURN VALUE

**list_remove_if()** returns the number of nodes removed.

## EXAMPLES

```
list: 1 -> 2 -> 3 -> 4 -> 4 -> 5
list_remove_if(&head, is_even, NULL)  -> 3       list: 1 -> 3 -> 5
list_reverse(&head)                              list: 5 -> 3 -> 1

list: 2 -> 2 -> 7
list_remove_if(&head, is_even, NULL)  -> 2       list: 7  (head changed)
```

## CONSTRAINTS

- No allocation; O(n) time; O(1) extra space; no recursion.
- Nodes that match can be anywhere: first, last, every one, or several in a
  row.

## NOTES

There's a version of **list_remove_if()** with no special case for the head
node at all. Try to find it.
