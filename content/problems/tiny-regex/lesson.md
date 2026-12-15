### Searching by trying

Some problems ask you to make a sequence of choices, where you can't tell
whether a choice was right until much later. **Backtracking** handles this
directly: make a choice, try to solve the rest, and if that fails, undo the
choice and try the next option. Recursion makes the "undo" free, because
returning from a call puts you back where you were.

Worked example, a related task: can some subset of `v[0 .. n-1]` add up to
exactly *target*?

```c
bool subset_sum(const int *v, size_t n, int target)
{
    if (target == 0)
        return true;                          /* the empty choice works */
    if (n == 0)
        return false;                         /* nothing left to choose */
    return subset_sum(v + 1, n - 1, target - v[0])   /* choice 1: use v[0] */
        || subset_sum(v + 1, n - 1, target);         /* choice 2: skip it */
}
```

Every call looks only at the **first** element and makes a decision about
it. The rest is the same problem on a shorter input. `||` tries the second
option only if the first fails. That's the backtracking.

The cost is the catch. With two choices per element, the worst case explores
2^n paths. Real regex engines that backtrack (Perl, PCRE, Java, Python) can
be driven into exponential time by patterns like `(a*)*b` on a long run of
`a`s, a denial-of-service class called ReDoS. Engines built on automata
(RE2, Go's `regexp`, grep) avoid it. For small patterns, backtracking is
simple and fast.

### Matching a pattern by its first element

Pattern matching decomposes the same way. Split it into two questions:

1. **Does the pattern match starting exactly here?** Look at the pattern's
   first element only and decide:
   - empty pattern: yes, everything has matched;
   - a single character (or `.`) that matches the current text character:
     consume one of each, and ask the same question about the rest;
   - anything else: no.
2. **Does it match anywhere?** Ask question 1 at every starting position of
   the text, including the position **after the last character**, where only
   patterns that can match an empty string succeed.

### Repetition is a choice

An element like `a*` can consume zero, one, two... characters, and you can't
know how many until you see whether the rest of the pattern matches
afterwards. In `a*ab` on `"aaab"`, the `a*` must take exactly two `a`s and
leave one. So try the options: zero repetitions (match the rest here), and
if that fails and the current character matches the atom, consume it and try
again. Each failed attempt backs off to the next option. The order (fewest
first or most first) changes nothing about whether the overall match
succeeds, only which match is found first.

To spot a starred element, **look one character ahead in the pattern**
before treating the first character as a plain literal: in `ab*`, the `b` is
not a literal `b` but the atom of `b*`. Anchors are positional: `^` means
"only at the start" when it's the first character of the pattern, and `$`
means "only at the end of the text" when it's the last. Anywhere else, they're
ordinary characters.
