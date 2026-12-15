---
title: hello
summary: your first C program, which prints two lines
kind: prog
introduces: [program]
reviews: []
rating: 400
minutes: 10
refs: [printf]
reading:
  - { title: "Beej's Guide to C: Hello, World!", url: "https://beej.us/guide/bgc/html/split/hello-world.html" }
takeaway: A C program is a function called main; printf turns values into text, and main's return value tells whoever ran the program whether it worked.
---

## SYNOPSIS

```
hello
```

## DESCRIPTION

Write a complete program that prints exactly these two lines, then exits
with status 0:

```
hello, world
6 * 7 = 42
```

The `42` must be **computed by your program**: pass the expression `6 * 7`
to **printf** and let a `%d` conversion print it. Don't type the digits into
the string. The tests can't tell the difference, but you can, and `%d` is the
point of the exercise.

Every character counts: lowercase `hello`, a comma, one space on each side of
`*` and `=`, and a newline at the end of each line.

## EXAMPLES

```
$ ./hello
hello, world
6 * 7 = 42
$ echo $?
0
```

## NOTES

Press **run** (or Ctrl-Enter) to compile your program and run the visible
tests. Press **submit** to run every test. If the compiler finds an error,
it is reported under the editor and marked on the line it happened.
