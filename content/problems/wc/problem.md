---
title: wc
summary: count lines, words and bytes on stdin, like wc with no options
kind: prog
introduces: [stdin]
reviews: [program, conditionals, loops]
rating: 800
minutes: 10
refs: [ctype.h, stdio-binary, ascii]
reading:
  - { title: "Beej's Guide to C: file input/output (reading characters)", url: "https://beej.us/guide/bgc/html/split/file-inputoutput.html" }
takeaway: "Read input with getchar into an int until it returns EOF, and carry whatever you need to remember from one byte to the next in a small state variable."
---

## SYNOPSIS

```
wc < file
```

## DESCRIPTION

Read **all bytes from stdin** and print three counts on one line, separated by
single spaces and followed by a newline:

```
LINES WORDS BYTES
```

- **LINES** is the number of newline bytes (`0x0a`). A final line that does
  not end in a newline is *not* counted, exactly like `wc -l`.
- **WORDS** is the number of maximal runs of non-whitespace bytes.
  Whitespace is what **isspace()** accepts in the C locale: space, `\t`,
  `\n`, `\v`, `\f` and `\r`. Every other byte, including `0x00` and every
  byte `>= 0x80`, is part of a word.
- **BYTES** is the total number of bytes read.

Print the counts in decimal with no padding. Empty input prints `0 0 0`.

## EXAMPLES

```
"hello world\n"          -> 1 2 12
"  two\tspaces  \n\n"    -> 2 2 16
"no newline"             -> 0 2 10
""                       -> 0 0 0
```

## CONSTRAINTS

- Input may contain any byte, including `0x00`. Read with `getchar` or
  `fread`, not `fgets` + `strlen`.
- Input is at most a few megabytes; `int` counts are wide enough.
