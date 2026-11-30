---
title: brainfuck
summary: interpret brainfuck with a wrapping tape and checked brackets
kind: prog
topics: [simulation, state-machines, parsing]
difficulty: 4
minutes: 30
refs: [stdio-binary, ascii]
---

## SYNOPSIS

```
brainfuck < program-then-input
```

## DESCRIPTION

Read **all of stdin**, split it into a program and the program's input, and
run the program.

### Splitting stdin

The **program** is every byte before the first line that consists of exactly
the single character `!`: either the two bytes `!\n`, or a lone `!` that is the
last byte of stdin. Such a line starts at offset 0 or right after a `\n`.
Everything after that `!\n` is the program's **input**. If there is no such
line, all of stdin is the program and the input is empty.

A line such as `!!` or ` !` is *not* the separator. Bytes of the separator line
itself belong to neither part.

### The machine

- A **tape** of 30000 cells, each an unsigned 8-bit value, all `0` at start.
  The data pointer starts at cell 0.
- Arithmetic wraps: `-` on `0` gives `255`, `+` on `255` gives `0`.
- The pointer wraps too: `<` on cell 0 moves to cell 29999, and `>` on cell
  29999 moves to cell 0.

Commands (every other byte is a comment and is ignored):

```
>   move the pointer right          <   move the pointer left
+   increment the cell              -   decrement the cell
.   write the cell to stdout as one byte
,   read one byte of input into the cell; at end of input, leave the cell unchanged
[   if the cell is 0, jump past the matching ]
]   if the cell is not 0, jump back to just after the matching [
```

### Bracket errors

Before running anything, check that the brackets match (nesting like
parentheses, comments ignored). If they do not, print exactly

```
error: unmatched [ at offset N
error: unmatched ] at offset N
```

(one line, whichever applies) where *N* is the 0-based byte offset in stdin
of the **unmatched bracket with the smallest offset**, and run nothing.

## EXAMPLES

```
stdin "++++++++[>++++++++<-]>+.\n"      ->  A
stdin ">,[>,]<[.<]\n!\nstressed"        ->  desserts
stdin "+[.]]"                           ->  error: unmatched ] at offset 4
```

## CONSTRAINTS

- The program and its input are each at most 1 MiB. Read stdin with `getchar`
  or `fread` into a growing buffer.
- Tested programs halt, write only bytes `0x01`-`0x7f`, and execute at most a
  few million commands, so finding a matching bracket must not rescan the
  program each time.
- The stack is small (8 KiB). Give the tape static storage or allocate it;
  a 30000-byte local array will crash.
