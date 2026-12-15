### What C is

C is a **compiled** language. You write text (the *source code*). A program
called a *compiler* checks it and translates it into instructions the machine
runs directly. Here the compiler runs inside your browser and the machine is
WebAssembly, but the idea is the same on every computer: source in, program
out, and then the program runs on its own.

If the compiler can't understand your source, you get an **error** with a
line number, and nothing runs at all. That's normal. Read the message, look
at that line (and the line before it, since a missing `;` is often only
noticed on the next line), fix it, and try again.

### The smallest useful program

```c
#include <stdio.h>

int main(void)
{
    printf("Hi there\n");
    return 0;
}
```

Line by line:

- `#include <stdio.h>` pulls in the declarations of the standard input and
  output functions, `printf` among them. Without it the compiler doesn't know
  what `printf` is.
- `int main(void)` starts the definition of a **function** named `main`.
  Every C program has exactly one, and running the program means calling it.
  `int` says it gives back an integer, and `(void)` says it takes no inputs.
- The braces `{ }` hold the function's **body**: a list of *statements*, run
  top to bottom. Each simple statement ends with a semicolon.
- `printf("Hi there\n");` prints text. The text between double quotes is a
  **string literal**. `\n` is an *escape sequence* that stands for one
  newline character. Nothing ends a line unless you print one.
- `return 0;` ends `main`, and the 0 becomes the program's **exit status**.
  By convention 0 means success and anything else means failure. Shells,
  scripts and these tests all look at it.

### printf prints values, not only text

`printf`'s first argument is a *format string*. It is printed as is, except
that every **conversion specification**, a `%` followed by a letter, is
replaced by the next argument after the format, converted to text:

```c
printf("%d apples\n", 3);                  /* 3 apples */
printf("%d + %d = %d\n", 2, 3, 2 + 3);     /* 2 + 3 = 5 */
```

`%d` means "a value of type `int`, printed in decimal". Arguments are matched
to conversions left to right, and there must be exactly one argument per
conversion. The arguments can be any expression: `2 + 3` is worked out
first, and printf receives the value 5. To print a literal percent sign, write
`%%`.

The arithmetic operators are the usual `+ - *` and `/`, with `*` and `/`
binding tighter than `+` and `-`, and parentheses to override that.
