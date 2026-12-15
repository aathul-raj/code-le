### A struct that points to its own type

A **linked list** stores each element in its own **node**, and each node
holds a pointer to the next:

```c
struct node {
    int value;
    struct node *next;      /* allowed: a pointer to an incomplete type */
};
```

```
head
 |
 v
+---+---+    +---+---+    +---+------+
| 1 | *-+--> | 2 | *-+--> | 3 | NULL |
+---+---+    +---+---+    +---+------+
```

The list itself is just a `struct node *head`, NULL when empty. Nodes are
usually separate heap blocks, so they can live anywhere in memory, and
adding or removing one in the middle is a matter of changing a single
pointer, with no shifting. The price: no indexing (reaching element *k* takes
*k* steps), a pointer's worth of overhead per element, and poor cache
locality. In practice arrays win more often than textbooks suggest, but
lists are everywhere in systems code: free lists, LRU orders, kernel queues.

### Walking a list

```c
size_t list_len(const struct node *n)
{
    size_t len = 0;
    for (; n != NULL; n = n->next)
        len++;
    return len;
}
```

### Functions that change the head

Adding a node at the front changes which node is first, so the function
needs to change the caller's `head` variable, which means it needs that
variable's **address**: a `struct node **`, as with `next_token`'s cursor.

```c
void push_front(struct node **head, struct node *n)
{
    n->next = *head;
    *head = n;
}
```

### Every link is a struct node * somewhere

Here's the idea this problem is about. Each node in the list is pointed at by
exactly one **link**: the first node by `head`, every other node by its
predecessor's `next` field. All of these links have the same type,
`struct node *`. So a `struct node **` can point at *any* link, whether
that's `head` or some node's `next`:

```
pp = &head            pp = &n1->next        pp = &n2->next
 |                     |                     |
 v                     v                     v
head ---> [1| next] ---> [2| next] ---> [3| NULL]
```

`*pp` is the current node, `pp = &(*pp)->next` moves to the next link, and
assigning `*pp = x` rewires whichever link `pp` points at, without caring
which one it is.

Worked example, a related task: insert a node into a list kept in ascending
order.

```c
void insert_sorted(struct node **head, struct node *n)
{
    struct node **pp = head;
    while (*pp != NULL && (*pp)->value < n->value)
        pp = &(*pp)->next;           /* step to the next link */
    n->next = *pp;                   /* n points at the rest */
    *pp = n;                         /* and the link points at n */
}
```

With the usual `prev`/`cur` pair, inserting before the first node is a
special case (`prev` is NULL, so `head` changes instead of `prev->next`).
With a pointer to the link, there's nothing special about the front, the
middle or the end. Removing a node works the same way, by making its link
skip over it.

### Reversing in place

Reversal is the other classic: walk the list once, turning each `next`
around to point backwards. You need three pointers: the reversed part so
far, the current node, and the rest, saved before you overwrite
`cur->next`. Draw it on paper for three nodes before you code it.
