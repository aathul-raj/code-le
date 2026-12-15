### Unions: one slot, several possible types

A **union** looks like a struct, but its members **share** the same storage.
It's as big as its largest member, and only one member holds a meaningful
value at a time: the last one written.

```c
union number {
    int    i;
    double d;
};                      /* sizeof is 8, not 12 */

union number n;
n.i = 42;               /* now n.d is garbage */
```

On its own, a union doesn't remember which member is live. So you pair it
with a **tag**, an enum that says which member is valid. That pair, a
**tagged union** (also called a sum type or variant), is how C represents "a
value that is one of several kinds", the job other languages give to
inheritance, `enum` with payloads (Rust) or algebraic data types.

```c
enum shape_kind { SHAPE_CIRCLE, SHAPE_RECT };

struct shape {
    enum shape_kind kind;
    union {
        struct { double r; } circle;
        struct { double w, h; } rect;
    } u;
};

double area(const struct shape *s)
{
    switch (s->kind) {
    case SHAPE_CIRCLE: return 3.141592653589793 * s->u.circle.r * s->u.circle.r;
    case SHAPE_RECT:   return s->u.rect.w * s->u.rect.h;
    }
    return 0;           /* unreachable while kind is valid */
}
```

The rule that keeps it safe: **check the tag before you touch the union**,
and handle every kind. Leave out the `default:` label, and the compiler can
warn (`-Wswitch`) when you add a kind and forget a case.

### Recursion

A function that calls itself is **recursive**. It's the natural way to
process data that's defined in terms of itself, such as a tree, whose nodes
have subtrees. Every recursive function has a **base case**, solved
directly, and a **recursive case**, which combines answers for smaller
pieces:

```c
struct tnode { int v; struct tnode *left, *right; };

int tree_sum(const struct tnode *t)
{
    if (t == NULL)
        return 0;                                          /* base case */
    return t->v + tree_sum(t->left) + tree_sum(t->right);  /* smaller pieces */
}
```

To trust a recursive function, don't trace the whole call tree in your head.
Assume the recursive calls return correct answers for the subtrees (they're
smaller, so eventually they reach the base case) and check that this call
combines them correctly. This is induction, and it's the key mental shift.

Each call gets its own stack frame, so depth costs memory. A million-deep
recursion overflows the stack, while a balanced tree with a million nodes is
only about 20 levels deep. When depth can't be bounded, use a loop with an
explicit stack instead.

### Freeing a tree: children first

```c
void tree_free(struct tnode *t)
{
    if (t == NULL)
        return;
    tree_free(t->left);         /* while t is still valid */
    tree_free(t->right);
    free(t);                    /* last: after this, t->left can't be read */
}
```

Freeing the parent first and then reading `t->left` is a use-after-free.
It might work in testing, because the bytes are usually still there, and
fail later in production. This is the **post-order** traversal: the
subtrees, then the node.

### Copying a tree, all or nothing

A deep copy is recursive too: copy the subtrees, then make a node pointing
at the copies. When a recursive call fails partway, the pieces already
copied belong to you and must be freed before you report failure, the same
unwinding rule as before. Free the right helper's way (the tree-freeing
function), not just the top node.

### Arithmetic you can trust

To evaluate `l op r` without undefined behaviour, compute it in a wider type
(`long long` holds every sum, difference and product of two `int`s), then
check the result against `INT_MIN` and `INT_MAX` before converting back.
Two more traps: division by zero, and `INT_MIN / -1`, whose true result,
2147483648, doesn't fit.
