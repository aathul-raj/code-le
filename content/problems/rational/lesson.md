### Grouping values that belong together

A **struct** bundles several named values, its *members*, into one new type:

```c
struct point {
    int x;
    int y;
};

struct point p = {3, 4};                 /* members in declaration order */
struct point q = {.y = 4, .x = 3};       /* or by name */
p.x = 10;                                /* the . operator picks a member */
```

`struct point` is now a type like `int`. In memory, a struct is its members
laid out in order (possibly with some padding between them, a detail for a
later problem).

### Structs are values

This is what sets C structs apart from objects in many other languages: a
struct variable **is** its data, not a reference to it. Assignment copies
every member, passing a struct to a function passes a copy, and returning a
struct returns a copy:

```c
struct point add(struct point a, struct point b)
{
    struct point r = {a.x + b.x, a.y + b.y};
    return r;                     /* the caller gets a copy of r */
}

struct point c = add(p, q);       /* p and q themselves are untouched */
```

For small structs like this one, passing by value is simple and safe.

### Pointers to structs, and ->

To **modify** a caller's struct, or to avoid copying a large one, pass a
pointer. Then `(*p).x` reaches a member, and because that's so common it has
its own operator, `p->x`:

```c
void scale(struct point *p, int k)
{
    p->x *= k;                    /* same as (*p).x *= k */
    p->y *= k;
}

scale(&c, 2);                     /* c changes */
```

A useful rule of thumb: take a `struct T` when you only read a small struct,
a `const struct T *` when you read a large one, and a `struct T *` when you
modify it.

### Headers share definitions

A struct definition usually lives in a **header file** (`.h`), so that every
`.c` file that uses the type sees the same definition. `#include "problem.h"`
pastes that file's text in, right where the line is. Quotes (instead of
`<...>`) mean "look next to my source first". `typedef` can give a struct a
shorter name, as in `typedef struct point Point;`, but here you'll write
`struct frac` in full.

### Invariants: a struct that is always valid

Here's where structs become a design tool. Decide on rules that every value
of the type obeys, called its **invariant**, and make every function that
creates or changes one restore those rules before returning. Then no other
code ever has to handle an "unnormalised" value. A time of day stored as
`{hours, minutes}` might promise `0 <= minutes < 60`:

```c
struct hm { int h, m; };

struct hm hm_make(int h, int m)          /* m >= 0 */
{
    struct hm t = {h + m / 60, m % 60};  /* move whole hours out of m */
    return t;
}
```

Functions that build a result from two valid inputs can produce something
invalid along the way, like `{1, 75}`, and then pass it through the same
normalising function before returning it.

### Wider arithmetic

A `long long` holds at least 64 bits. When two `int`s are multiplied, the
multiplication happens in `int`, and a product past 2147483647 is already
broken before you store it anywhere. Convert one operand first, and the whole
multiplication happens in 64 bits: `(long long)a * b`. Convert back with
`(int)x` once the value fits again.
