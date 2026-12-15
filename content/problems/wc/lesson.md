### Programs that read

Most Unix tools are *filters*: they read bytes from **standard input**
(stdin), do something, and write to **standard output** (stdout). When you
run `wc < file`, the shell connects the file to the program's stdin. Here the
tests do the same with their own input.

`getchar()` from `<stdio.h>` reads **one byte** from stdin and returns it as
an `int` from 0 to 255. When there is nothing left, it returns the special
value **EOF** (end of file), which is negative and so can't be confused with
any byte. The standard reading loop is:

```c
int c;                          /* int, not char: see below */
while ((c = getchar()) != EOF) {
    /* use c, a value from 0 to 255 */
}
```

The condition does two things: it assigns `getchar()`'s result to *c*, and
then compares that value with EOF. The parentheses around the assignment are
required, because `!=` binds tighter than `=`.

### Why the variable must be an int

A byte can be any of 256 values, and EOF is a 257th. A `char` has only 256
values. If you store the result in a `char`, either the byte 0xff becomes
indistinguishable from EOF and the loop stops early, or EOF turns into an
ordinary byte and the loop never stops. Which one happens depends on whether
`char` is signed on the machine. Both are bugs, so always use `int`.

### Bytes are numbers

A character in single quotes is just its byte value: `'A'` is 65 and `'\n'`
is 10. So `c == '\n'` asks "is this byte a newline?". The `<ctype.h>` header
classifies bytes: `isspace(c)` is true for the six whitespace bytes `' '`,
`'\t'`, `'\n'`, `'\v'`, `'\f'` and `'\r'`, `isdigit(c)` for `'0'`..`'9'`, and
so on. These functions take exactly the kind of value `getchar` returns, so
you can pass *c* straight in.

### Remembering something between bytes

Some questions can't be answered by looking at one byte alone. "Where does a
word start?" depends on whether the **previous** byte was a space. Keep that
fact in a variable that survives from one pass of the loop to the next.

Worked example, a related count: how many lines are **blank** (contain no
bytes other than the newline)?

```c
int c, blank = 0;
int at_line_start = 1;      /* state: nothing seen yet on this line */
while ((c = getchar()) != EOF) {
    if (c == '\n') {
        if (at_line_start)  /* a newline right after a newline */
            blank++;
        at_line_start = 1;
    } else {
        at_line_start = 0;
    }
}
printf("%d\n", blank);
```

The variable `at_line_start` is a tiny **state machine** with two states.
Every byte either keeps the state or moves to the other one, and the answer is
counted at the moments a particular transition happens. Keep the state
transitions simple and explicit, and the strange inputs (empty input, a
last line without a newline, runs of spaces) handle themselves.

### Printing several numbers

```c
printf("%d %d %d\n", a, b, c);
```

One `%d` per value, in order, separated by whatever literal text you put
between them.
