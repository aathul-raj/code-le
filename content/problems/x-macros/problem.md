---
title: status_name
summary: generate lookup functions from one X-macro table, and a family of typed stacks from one macro
kind: fn
introduces: [preprocessor]
reviews: [strings, structs, arrays, function-pointers]
rating: 2150
minutes: 25
refs: []
reading:
  - { title: "Beej's Guide to C: the C preprocessor", url: "https://beej.us/guide/bgc/html/split/the-c-preprocessor.html" }
  - { title: "Wikipedia: X macro", url: "https://en.wikipedia.org/wiki/X_macro" }
takeaway: "Keep facts in one place and let the preprocessor stamp out the code that uses them: X-macro tables for parallel data, ## to paste names for type-specialised code, # to turn names into strings."
---

## SYNOPSIS

```c
#include "problem.h"

const char *status_name(int code);
const char *status_reason(int code);
int         status_from_name(const char *name);
size_t      status_count(void);

/* from DECLARE_STACK(int, int), DECLARE_STACK(dbl, double) and
   DECLARE_STACK(str, const char *) in problem.h: */
void stack_int_init(struct stack_int *s);
int  stack_int_push(struct stack_int *s, int v);
int  stack_int_pop(struct stack_int *s, int *out);
/* ... and the same three for stack_dbl (double) and stack_str (const char *) */
```

`problem.h` is provided. It defines **HTTP_STATUS_TABLE**, a table of 36
HTTP status codes as an X-macro:

```c
#define HTTP_STATUS_TABLE(X)                              \
    X(CONTINUE,               100, "Continue")            \
    X(SWITCHING_PROTOCOLS,    101, "Switching Protocols") \
    X(OK,                     200, "OK")                  \
    ...                                                   \
    X(IM_A_TEAPOT,            418, "I'm a teapot")        \
    ...                                                   \
    X(VERSION_NOT_SUPPORTED,  505, "HTTP Version Not Supported")
```

It uses the table once already, to generate `enum http_status`
(`HTTP_OK = 200`, `HTTP_NOT_FOUND = 404`, ...). It also defines a
**DECLARE_STACK** macro and uses it to declare three stack types and their
functions.

## DESCRIPTION

### Part 1: the status table

**status_name()** returns the name of status *code* as a string, as written
in the table: `status_name(404)` is `"NOT_FOUND"`. It returns NULL for a
code that isn't in the table.

**status_reason()** returns the reason phrase: `status_reason(404)` is
`"Not Found"`. It returns `"Unknown"` for a code that isn't in the table.

**status_from_name()** returns the code whose name is exactly *name*
(case-sensitive), or -1.

**status_count()** returns the number of entries in the table.

Generate these from **HTTP_STATUS_TABLE**. Don't copy the table: if an entry
were added to the table, your functions should pick it up when recompiled,
without any other change.

### Part 2: typed stacks

Define the nine functions that **DECLARE_STACK** declares. Each stack holds
up to `STACK_CAP` (16) items in `items[0 .. len-1]`, with the top at
`items[len - 1]`.

**stack_NAME_init()** makes the stack empty.

**stack_NAME_push()** pushes *v* and returns 0, or returns -1 if the stack
is full.

**stack_NAME_pop()** removes the top item, stores it in *\*out* and returns
0, or returns -1 if the stack is empty, leaving *\*out* untouched.

Write the bodies once, in a `DEFINE_STACK(NAME, T)` macro of your own, and
expand it three times.

## RETURN VALUE

As described.

## EXAMPLES

```
status_name(200)               -> "OK"
status_reason(418)             -> "I'm a teapot"
status_reason(299)             -> "Unknown"
status_from_name("NOT_FOUND")  -> 404
status_from_name("not_found")  -> -1
status_count()                 -> 36

struct stack_str s;
stack_str_init(&s);
stack_str_push(&s, "a");  stack_str_push(&s, "b");
stack_str_pop(&s, &p)          -> 0, p = "b"
```
