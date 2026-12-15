### Functions have addresses too

A function's name, used without calling it, is a pointer to its code. You can
store that pointer, pass it to another function, and call through it later.
The type spells out the parameters and return type:

```c
int add(int a, int b) { return a + b; }
int mul(int a, int b) { return a * b; }

int (*op)(int, int) = add;     /* op points to a function (int, int) -> int */
op(2, 3);                      /* 5: calls add */
op = mul;
op(2, 3);                      /* 6: same call, different function */
```

The parentheses in `int (*op)(int, int)` matter: `int *op(int, int)` would
declare a function returning `int *`. Declarations like that are hard to
read, so a `typedef` usually names the type once:

```c
typedef int (*binop)(int, int);
int fold(const int *v, size_t n, int init, binop f)
{
    for (size_t i = 0; i < n; i++)
        init = f(init, v[i]);
    return init;
}

fold(v, n, 0, add);            /* sum */
fold(v, n, 1, mul);            /* product */
```

A function you pass for someone else to call is a **callback**. Callbacks
are how C does what other languages use interfaces, lambdas or virtual
methods for: the allocator in int-vector was a struct of them.

### Generic code: void *, a size, and a callback

The standard library's `qsort` sorts arrays of **any** type:

```c
void qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *));
```

It never knows the element type. It knows where the array starts, how many
bytes each element takes, and whom to ask about order. Element *i* is
*i* × *size* bytes from the start, so it works through a byte pointer:

```c
char *elem_i = (char *)base + i * size;      /* void * has no arithmetic */
```

Moving an element means copying *size* bytes (with `memcpy`, or a loop).
Comparing two elements means calling `cmp` on their addresses.

### Writing comparators

A comparator receives `const void *`s pointing at two elements, converts
them back to the real type, and compares:

```c
int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);      /* not x - y: that overflows for big gaps */
}

struct person { int age; char name[8]; };
int by_age(const void *a, const void *b)
{
    const struct person *p = a, *q = b;
    return (p->age > q->age) - (p->age < q->age);
}
```

### Worked example: count the elements that match

```c
typedef int (*pred_fn)(const void *elem);

size_t count_if(const void *base, size_t n, size_t size, pred_fn pred)
{
    const unsigned char *p = base;
    size_t c = 0;
    for (size_t i = 0; i < n; i++)
        if (pred(p + i * size))
            c++;
    return c;
}

int is_adult(const void *e) { return ((const struct person *)e)->age >= 18; }
count_if(people, n, sizeof people[0], is_adult);
```

### Stability

A sort is **stable** if equal elements keep their original order. That's
what lets you sort by one key and then by another (sort people by name, then
stably by age: within each age, names stay sorted). Insertion sort is stable
when it only moves an element left past elements **strictly greater** than
it. Moving it past equal ones too reorders them. `qsort` makes no stability
promise at all.

### Binary search for the first match

Plain binary search stops at *any* equal element. To find the **first**,
keep a half-open range `[lo, hi)` that's known to contain the answer, and
look at the middle: if it's less than the key, the answer is to its right
(`lo = mid + 1`), otherwise it's at the middle or left of it (`hi = mid`).
When `lo == hi`, `lo` is the first position whose element isn't less than
the key. Check that element is equal, and that `lo < n`. Compute the middle
as `lo + (hi - lo) / 2`, which can't overflow the way `(lo + hi) / 2` can.
