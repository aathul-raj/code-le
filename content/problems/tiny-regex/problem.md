---
title: match
summary: a tiny regular expression matcher for c . ^ $ *
kind: fn
introduces: [backtracking]
reviews: [recursion, strings, pointer-arith]
rating: 2400
minutes: 30
refs: [ascii]
reading:
  - { title: "Brian Kernighan: A Regular Expression Matcher (Beautiful Code)", url: "https://www.cs.princeton.edu/courses/archive/spr09/cos333/beautiful.html" }
  - { title: "Russ Cox: Regular Expression Matching Can Be Simple And Fast", url: "https://swtch.com/~rsc/regexp/regexp1.html" }
takeaway: "Backtracking explores choices recursively: try one option, and if the rest fails, fall back and try the next; it's simple and correct, but adversarial inputs can make it exponential."
---

## SYNOPSIS

```c
int match(const char *re, const char *text);
```

## DESCRIPTION

**match()** reports whether the regular expression *re* matches **anywhere**
in the NUL-terminated string *text*. Both are NUL-terminated. The
expression language is:

```
c     any literal character other than the specials below matches itself
.     matches any single character
^     at the very start of re: anchors the match to the start of text
$     at the very end of re: anchors the match to the end of text
x*    zero or more repetitions of the atom x (a literal or .)
```

Details:

- `^` anywhere other than the first character of *re* is a literal `^`.
  `$` anywhere other than the last character is a literal `$`.
- A `*` that has no atom before it (the first character of *re*, or right
  after a leading `^`) is a literal `*`. *re* never contains `**`.
- `*` binds to the single preceding character: `ab*` is `a` followed by any
  number of `b`.
- "Matches anywhere" includes matching the **empty string**: at the start,
  between characters, or at the end of *text*. So `a*` matches every
  text, including `""`; the empty *re* matches every text; and `x*$`
  matches `"abc"` (empty match at the end).

## RETURN VALUE

1 if *re* matches somewhere in *text*, 0 otherwise.

## EXAMPLES

```
match("ab", "xaby")        -> 1
match("^ab", "xab")        -> 0
match("a.c$", "zzabc")     -> 1
match("ca*t", "ct")        -> 1
match("ca*t", "caaat")     -> 1
match("^a*b$", "aaab")     -> 1
match("a*", "")            -> 1
match("^$", "")            -> 1
match("^$", "x")           -> 0
match("a^b", "a^b")        -> 1    (^ is literal here)
```

## CONSTRAINTS

- *re* is at most 32 characters and *text* at most 100.
- No library regex functions. No allocation.
