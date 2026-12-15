---
title: expr_eval
summary: evaluate, count, deep-copy and free arithmetic expression trees made of tagged unions
kind: fn
introduces: [tagged-unions, recursion]
reviews: [heap, error-cleanup, undefined-behavior, conversions]
rating: 1950
minutes: 30
refs: [malloc]
reading:
  - { title: "Beej's Guide to C: unions", url: "https://beej.us/guide/bgc/html/split/structs-ii-more-fun-with-structs.html#unions" }
  - { title: "Wikipedia: tagged union", url: "https://en.wikipedia.org/wiki/Tagged_union" }
takeaway: "A tagged union is an enum that says which union member is live; switch on the tag everywhere, and let recursive functions follow the shape of the data, freeing children before their parent."
---

## SYNOPSIS

```c
#include "problem.h"

enum expr_kind { EXPR_NUM, EXPR_NEG, EXPR_ADD, EXPR_SUB, EXPR_MUL, EXPR_DIV };

struct expr {
    enum expr_kind kind;                        /* says which member of u is valid */
    union {
        int num;                                /* EXPR_NUM */
        struct expr *arg;                       /* EXPR_NEG */
        struct { struct expr *l, *r; } bin;     /* EXPR_ADD .. EXPR_DIV */
    } u;
};

int          expr_eval(const struct expr *e, int *out);
size_t       expr_count(const struct expr *e);
struct expr *expr_clone(const struct expr *e);
void         expr_free(struct expr *e);
```

## DESCRIPTION

A `struct expr` is one node of an arithmetic expression tree. `EXPR_NUM` is
a number (`u.num`), `EXPR_NEG` negates its one operand (`u.arg`), and the
other four kinds apply `+ - * /` to a left and right operand (`u.bin.l`,
`u.bin.r`). Every node is its own **mem_alloc()** block of
`sizeof(struct expr)` bytes, and no node appears twice in a tree.

**expr_eval()** computes the value of the tree with `int` arithmetic.
Division truncates toward zero, like C's `/`. If **any** operation in the
tree divides by zero or has a mathematical result outside the range of
`int`, it returns -1 and leaves *\*out* alone. Otherwise it stores the value
in *\*out* and returns 0.

**expr_count()** returns the number of nodes in the tree.

**expr_clone()** returns a deep copy of the tree: new nodes from
**mem_alloc()**, sharing nothing with the original. If an allocation fails,
it returns NULL and nothing it allocated is left allocated.

**expr_free()** releases every node of the tree with **mem_free()**.
`expr_free(NULL)` does nothing.

Trees are at most 1000 levels deep, so recursion is fine.

## RETURN VALUE

As described.

## EXAMPLES

```
e = (1 + 2) * -(3)
          MUL
         /   \
       ADD   NEG
      /  \     \
     1    2     3

expr_eval(e, &v)        -> 0, v = -9
expr_count(e)           -> 6

7 / -2                  -> 0, v = -3
(1 / 0) * 0             -> -1           any division by zero fails
2147483647 + 1          -> -1           outside int
(2147483647 + 1) - 1    -> -1           even if the final value would fit
```
