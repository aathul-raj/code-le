### A program that edits your program

Before the compiler proper sees your code, the **preprocessor** rewrites
it: `#include` pastes in a file, `#define` sets up text substitutions, and
`#if` keeps or drops lines. It works on **tokens** (names, numbers,
punctuation) and knows nothing about types, scopes or values. That makes it
both powerful and dangerous.

### Macros, and their classic traps

```c
#define BUF_SIZE 4096                   /* object-like: a named constant */
#define SQUARE(x) ((x) * (x))           /* function-like */
```

A function-like macro substitutes its arguments **as text**, so:

- **Parenthesise every use of a parameter, and the whole body.** With
  `#define SQUARE(x) x * x`, `SQUARE(a + 1)` becomes `a + 1 * a + 1`.
- **Arguments can be evaluated more than once.** `SQUARE(i++)` increments
  `i` twice, which is undefined behaviour. Prefer a `static inline` function
  whenever one would do.
- **Statement-like macros go in `do { ... } while (0)`**, so they act as a
  single statement after an `if` and need a trailing semicolon like any
  other.
- A macro spans one logical line, so long ones end each line with `\`.

### Two operators that only macros have

- `#param` turns an argument into a **string literal**: with
  `#define NAME(x) #x`, `NAME(NOT_FOUND)` is `"NOT_FOUND"`.
- `a ## b` **pastes two tokens** into one: with
  `#define FN(n) stack_##n##_push`, `FN(int)` is `stack_int_push`.

Adjacent string literals are joined by the compiler, so `"E" "PERM"` is
`"EPERM"`. Arguments used with `#` or `##` are not macro-expanded first. A
plain argument is.

### X-macros: one table, many views

Data that has several parallel representations (an enum, a name table, a
description table, a parser) tends to drift out of sync when each is
written by hand. An **X-macro** keeps the data in one list, written as
calls to a macro parameter `X`, and generates each view by passing in a
different `X`.

Worked example, a related task: the instruction set of a small virtual
machine.

```c
#define OPCODES(X)          \
    X(PUSH, 1)              \
    X(ADD,  0)              \
    X(JMP,  1)              \
    X(HALT, 0)

/* view 1: the enum  ->  OP_PUSH, OP_ADD, OP_JMP, OP_HALT, OP_COUNT */
enum op {
#define X(name, nargs) OP_##name,
    OPCODES(X)
#undef X
    OP_COUNT
};

/* view 2: names, indexed by opcode  ->  "PUSH", "ADD", ... */
static const char *const op_names[] = {
#define X(name, nargs) #name,
    OPCODES(X)
#undef X
};

/* view 3: a function, as a switch with one case per entry */
int op_nargs(enum op o)
{
    switch (o) {
#define X(name, nargs) case OP_##name: return nargs;
    OPCODES(X)
#undef X
    default: return -1;
    }
}
```

Adding an instruction is now a one-line change, and every view picks it up.
`#undef X` after each use frees the name for the next view. Counting entries
is another view: `#define X(...) + 1` and then `0 OPCODES(X)` expands to
`0 + 1 + 1 + 1 + 1`.

### Generating code per type

C has no templates, but a macro with `##` can stamp out a family of
type-specialised functions and structs from one definition:

```c
#define DEFINE_MAX(NAME, T) \
    T max_##NAME(T a, T b) { return a > b ? a : b; }

DEFINE_MAX(int, int)          /* int    max_int(int a, int b)       */
DEFINE_MAX(dbl, double)       /* double max_dbl(double a, double b) */
```

Pass the name and the type separately: `const char *` can't be pasted into a
function name, but `str` can. Compiler errors inside such macros point at
the line where they were expanded. Running the compiler with `-E` shows the
code after preprocessing, which is the first thing to try when a macro
misbehaves.
