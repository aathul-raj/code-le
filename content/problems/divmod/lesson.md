### Every variable has an address

Memory is a long row of numbered bytes. Every variable occupies some of them,
and the number of its first byte is its **address**. The `&` operator gives
you that address:

```c
int x = 42;
int *p = &x;      /* p is a "pointer to int" holding x's address */
```

```
          address 1000        address 2000
        +-------------+     +-------------+
x       |     42      |  p  |    1000     |----> points at x
        +-------------+     +-------------+
```

`int *p` declares *p* as a variable that holds the address of an `int`. A
pointer is an ordinary value: you can copy it, compare it and pass it to
functions.

The `*` operator goes the other way. `*p` **is** the variable *p* points at.
You can read it or assign to it:

```c
*p = 7;           /* x is now 7 */
int y = *p + 1;   /* 8 */
```

So `*` means two different things in two different places. In a
declaration, `int *p` says what type *p* has. In an expression, `*p` follows
the pointer.

### Why functions need pointers

Arguments are copies. This function swaps its own copies and changes nothing
outside:

```c
void broken_swap(int a, int b) { int t = a; a = b; b = t; }
```

Each call gets a fresh **stack frame** holding its parameters and locals, and
the frame disappears when the function returns. To change a variable that
lives in the **caller's** frame, the function needs its address:

```
caller's frame:   x = 1   y = 2
                  ^       ^
                  |       |
callee's frame:   a ------+-- holds &x
                  b ----------holds &y        *a = ... writes to x
```

This is also how a function returns more than one value: the caller passes
the addresses of variables to fill in, called **out-parameters**. It's why
you wrote `scanf("%d", &n)`: scanf needed `&n` to store into *n*.

### NULL

A pointer can hold the special value **NULL** (from `<stddef.h>`), meaning
"points at nothing". Following a NULL pointer is undefined behaviour. On most
systems it crashes, and on others, like this WebAssembly target, it silently
reads or writes address 0. APIs often use NULL for "I don't need this
result", and then the function must **check before every write**.

### Worked example: two results and an optional one

Split a number of seconds into minutes and seconds. The caller might want
only one of the two:

```c
void split_seconds(int total, int *min, int *sec)   /* total >= 0 */
{
    if (min != NULL)
        *min = total / 60;
    if (sec != NULL)
        *sec = total % 60;
}

int m, s;
split_seconds(135, &m, &s);      /* m = 2, s = 15 */
split_seconds(135, NULL, &s);    /* only s */
```

A careful API also decides what happens on failure. Here's a good rule: if
the function fails, it **leaves the outputs untouched**, so the caller's
variables never hold half an answer. That means computing everything first
and storing only at the end.

### Arrays are passed as pointers

You've already used `const int v[]`. As a parameter, that is exactly the same
as `const int *v`: a pointer to the first element, and `v[i]` reads the
*i*-th element after it. The next problem shows what that really means.
