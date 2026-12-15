### Who owns the links?

The list from list-remove-if put the payload and the link in one node type:
`struct node { int value; struct node *next; }`. A **generic** list in that
style needs nodes that point at the data, `struct node { void *data; ... }`,
which costs one extra allocation per element, an extra pointer hop on every
access, and a failure path on every insert.

An **intrusive** list turns it around: the link is a member *inside* your
own struct, and the list code only ever sees links.

```c
struct list_node { struct list_node *prev, *next; };

struct task {
    int id;
    struct list_node link;      /* this task's membership in some list */
    int priority;
};
```

Inserting a task into a list allocates nothing and can't fail. An object can
be in several lists at once by having several link members. Removing an
object is O(1) given only the object. This is how the Linux kernel, most
game engines and many allocators build their data structures.

### From the link back to the object: container_of

The list hands you a `struct list_node *`, which points at the `link`
member, somewhere *inside* a `struct task`. To get the task, step back by the
member's offset. `offsetof(type, member)`, from `<stddef.h>`, is that offset
in bytes, and pointer arithmetic on `char *` counts bytes:

```c
#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

struct list_node *n = /* ... */;
struct task *t = container_of(n, struct task, link);
```

```
struct task at 0x1000:   id       link.prev   link.next   priority
                         0x1000   0x1008      0x1010      0x1018
                                  ^
                                  n points here; offsetof(struct task, link) == 8
```

Casting `(struct task *)n` directly is only right when the link is the
**first** member. Otherwise you'd read `id` from inside `link`. (The offset
here is 8 because `link` holds pointers, which need 8-byte alignment on a
64-bit machine; on this site's 32-bit compiler it's 4. That's exactly why you
ask `offsetof`.)

### Worked example: an intrusive stack

```c
struct snode { struct snode *next; };
struct job { int id; struct snode link; };

void push(struct snode **top, struct snode *n) { n->next = *top; *top = n; }

struct job *pop_job(struct snode **top)
{
    struct snode *n = *top;
    if (n == NULL)
        return NULL;
    *top = n->next;
    return container_of(n, struct job, link);
}

struct job a = {1, {NULL}}, b = {2, {NULL}};
struct snode *top = NULL;
push(&top, &a.link);
push(&top, &b.link);
pop_job(&top)->id;      /* 2 */
```

### Circular, doubly linked, with a sentinel

The standard intrusive list is **circular** with a **sentinel** head: the
head is a `struct list_node` that isn't an element, and an empty list is a
head pointing at itself both ways. Every element then always has a real
`prev` and `next` (the first element's `prev` is the head), so insertion and
removal never test for "first" or "last". Removal needs only the node itself:
point its neighbours at each other.

One trap remains: a loop that calls something which might **remove the
current node** must read `next` *before* the call, because after removal the
node's links no longer lead through the list. The kernel's name for that
loop is `list_for_each_safe`.
