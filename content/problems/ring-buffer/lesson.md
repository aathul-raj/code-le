### An invariant is a promise about state

An **invariant** is a statement about a data structure that is true whenever
no operation is running: "`len <= cap`", "`items[count]` is NULL", "the
list is sorted". Every function may assume it on entry, and must restore it
before returning. Invariants are how you reason about code you can't test
exhaustively: if every operation preserves the invariant, no sequence of
operations can break it.

Good representations make invariants **simple**. A useful test: can every
field combination that satisfies the invariant be interpreted in exactly one
way? If two different situations share one representation, you'll end up
with special cases, flags and bugs.

### The ring buffer's ambiguity

A ring buffer is a FIFO queue in a fixed array, where reading and writing
positions chase each other around. The textbook version keeps two indices in
`[0, cap)`: `head` (where the next write goes) and `tail` (the next read).
But when `head == tail`, is the buffer empty or full? Both states look the
same. The usual patches are a separate `count` field (two things to keep in
sync), a `full` flag (special cases in every operation), or leaving one slot
always unused (wasting space, and still confusing).

### Free-running counters

A cleaner representation: **never reduce the counters**. `head` counts every
byte ever written, and `tail` every byte ever consumed. They only grow, and
the invariant is

```
0 <= head - tail <= cap        (computed in unsigned arithmetic)
```

- length = `head - tail`, so empty (0) and full (`cap`) are different numbers;
- stream byte number *k* lives at `buf[k % cap]`.

No flags, no wasted slot.

### What happens when the counters wrap

A `uint32_t` counter wraps from 4294967295 to 0 after 4 GB. Unsigned
arithmetic is modulo 2^32, so **subtraction still gives the right distance**
across the wrap:

```c
uint32_t tail = 0xFFFFFFFE, head = tail + 3;   /* head wrapped around to 1 */
head - tail                                    /* 1 - 4294967294 = 3 (mod 2^32) */
tail < head                                    /* FALSE: comparisons break */
```

The rule: **compare differences, never the counters themselves.**

`k % cap` stays continuous across the wrap only if *cap* divides 2^32, in
other words if *cap* is a **power of two**. Then `k % cap` is `k & (cap - 1)`,
and position 0xFFFFFFFF is followed by position 0, just as it should be. A
power of two has exactly one bit set, so `cap & (cap - 1)` is 0 for powers
of two (and for 0, which you must reject separately).

### Worked example: a sequence-number window

The same "compare differences" idea is how TCP compares 32-bit sequence
numbers that wrap:

```c
/* Is a at or after b, assuming they're less than 2^31 apart? */
bool seq_after_eq(uint32_t a, uint32_t b)
{
    return (uint32_t)(a - b) < 0x80000000u;
}
seq_after_eq(2, 0xFFFFFFFE)    /* true: 2 is 4 steps after 0xFFFFFFFE */
```

### Copies that wrap around the end

A run of *n* bytes starting at array index *i* may run off the end of the
array. Split it into at most two `memcpy`s: `min(n, cap - i)` bytes at `i`,
then the remainder at index 0.
