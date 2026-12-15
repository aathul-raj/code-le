---
title: caesar
summary: shift letters around the alphabet and count them, without tripping over non-ASCII bytes
kind: fn
introduces: [chars]
reviews: [strings, arrays, int-division]
rating: 950
minutes: 20
refs: [ascii, ctype.h]
reading:
  - { title: "ASCII table (man 7 ascii)", url: "https://man7.org/linux/man-pages/man7/ascii.7.html" }
takeaway: "Characters are small integers you can do arithmetic on, but a plain char may be negative: convert to unsigned char before you use one as an index or pass it to <ctype.h>."
---

## SYNOPSIS

```c
void caesar(char s[], int shift);
void letter_counts(const char s[], int counts[26]);
```

## DESCRIPTION

**caesar()** applies a Caesar cipher to the string *s* in place. Every ASCII
letter is replaced by the letter *shift* positions later in the alphabet,
wrapping around from `z` to `a`. Uppercase letters stay uppercase and
lowercase stay lowercase. Every other byte, including digits, punctuation and
any byte `>= 0x80`, is left alone. *shift* can be any `int`: negative shifts
go backwards, and shifts of 26 or more wrap around as many times as needed.

**letter_counts()** sets `counts[0]` to the number of `a`s and `A`s in *s*,
`counts[1]` to the number of `b`s and `B`s, and so on up to `counts[25]` for
`z`. It sets all 26 counts, so letters that don't occur get 0. Other bytes are
ignored. *counts* has exactly 26 elements. Never write outside them.

## RETURN VALUE

None. Both functions return their results through the arrays they're given.

## EXAMPLES

```
"Hello, World!"  shift 3     -> "Khoor, Zruog!"
"xyz"            shift 2     -> "zab"
"abc"            shift -1    -> "zab"
"abc"            shift 27    -> "bcd"
"Caf\xc3\xa9"    shift 1     -> "Dbg\xc3\xa9"     (the UTF-8 é is untouched)

letter_counts("Banana!", counts)   -> counts[0] = 3, counts[1] = 1, counts[13] = 2, others 0
```

## CONSTRAINTS

- The input strings may contain any byte from 1 to 255.
- No tables of all 52 letters: use character arithmetic.
