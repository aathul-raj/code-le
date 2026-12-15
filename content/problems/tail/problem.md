---
title: tail
summary: print the last K lines of stdin with a ring buffer of lines
kind: prog
introduces: [unbounded-input]
reviews: [stdin, dynamic-arrays, heap, int-division]
rating: 1750
minutes: 25
refs: [reading-lines, argv, malloc]
reading:
  - { title: "man 1 tail", url: "https://man7.org/linux/man-pages/man1/tail.1.html" }
takeaway: "When input has no size limit, no fixed buffer is big enough: read into storage that grows, keep only what you still need (here, K lines in a ring), and reuse buffers instead of reallocating per item."
---

## SYNOPSIS

```
tail [-n K] < file
```

## DESCRIPTION

Print the last *K* lines of stdin, in their original order. With no
arguments, *K* is 10. Otherwise the arguments are exactly `-n` and a decimal
integer `0 <= K <= 100000` (`argv[1]` and `argv[2]`). Arguments are always
well formed.

- A line is the bytes up to and including a `\n`. If the input does not end
  in `\n`, the bytes after the last `\n` form a final line, and it is one of
  the lines that counts. Input that does end in `\n` has no extra empty line
  after it.
- If the input has fewer than *K* lines, print all of them.
- `-n 0` prints nothing.
- Print each line followed by `\n`. (For a final line that had no `\n`,
  printing one is optional.)
- **Lines can be of any length**, and the input can be much longer than *K*
  lines.

## EXAMPLES

```
printf 'one\ntwo\nthree\nfour\n' | tail -n 2     ->  three
                                                     four
printf 'a\nb\nc' | tail -n 5                     ->  a
                                                     b
                                                     c
```

## CONSTRAINTS

- Keep at most *K* lines in memory at once: a ring buffer of *K* line
  buffers, reusing each slot's storage when it is overwritten. Do not read
  the whole input into memory.
- Input contains no `0x00` bytes.
