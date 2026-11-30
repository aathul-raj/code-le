---
title: glob_match
summary: shell-style wildcard matching with * ? and [classes], without blowup
kind: fn
topics: [strings, algorithms, parsing]
difficulty: 4
minutes: 30
refs: [ascii]
---

## SYNOPSIS

```c
int glob_match(const char *pat, const char *str);
```

## DESCRIPTION

**glob_match()** reports whether the **whole** NUL-terminated string *str*
matches the shell-style pattern *pat*. Pattern syntax:

```
*        any sequence of characters, including the empty one
?        exactly one character
[...]    exactly one character from the class (see below)
c        any other character matches itself
```

There is no escape character, and `/` and leading `.` are ordinary
characters (no path semantics).

**Classes.** A class starts at `[` and ends at the next `]`, except that a
`]` **immediately** after the `[` (or after `[!`) is a literal member
rather than the end. Inside:

- `!` as the first character negates the class: it matches any one
  character **not** in it.
- `a-z` is a range: it matches any character *c* with `'a' <= c <= 'z'`,
  comparing as `unsigned char`. A `-` that is the first or last character of
  the class is a literal `-`.
- every other character is a literal member.

So `[]a]` matches `]` or `a`, `[!]]` matches anything but `]`, and `[a-]`
matches `a` or `-`. A class always consumes exactly one character of *str*,
so it never matches at the end of *str*.

If a `[` has no closing `]`, it is not a class: the `[` matches a literal
`[`, and matching continues with the next pattern character.

## RETURN VALUE

1 if *str* matches *pat*, otherwise 0.

## EXAMPLES

```
glob_match("*.c", "main.c")          -> 1
glob_match("*.c", "main.h")          -> 0
glob_match("a?c", "abc")             -> 1
glob_match("[a-c]x", "bx")           -> 1
glob_match("[!a-c]x", "bx")          -> 0
glob_match("*", "")                  -> 1
glob_match("a*b*c", "aXbYbZc")       -> 1
glob_match("[]]", "]")               -> 1
glob_match("[ab", "[ab")             -> 1    (unterminated: literal)
```

## CONSTRAINTS

- Patterns and strings can be thousands of characters long. Running time
  must be **O(len(pat) * len(str))** or better. A hidden test uses a
  pathological pattern with many `*`s on which naive recursive
  backtracking takes exponential time and times out.
- No allocation, no `fnmatch`.
