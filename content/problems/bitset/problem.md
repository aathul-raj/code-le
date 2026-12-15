---
title: bitset
summary: a fixed-size bit set over 64-bit words with count and find-next
kind: fn
introduces: [bitwise]
reviews: [structs, int-types, int-division]
rating: 1500
minutes: 20
refs: [bitwise-ops, stdint.h]
reading:
  - { title: "Sean Eron Anderson: Bit Twiddling Hacks", url: "https://graphics.stanford.edu/~seander/bithacks.html" }
takeaway: "Bit i of a word array lives in word i / 64 at position i % 64; build masks from a constant that already has the word's type, and never shift by the full width."
---

## SYNOPSIS

```c
#include "problem.h"

typedef struct {
    uint64_t *words;  /* bitset_words(nbits) words, caller-owned */
    size_t nbits;
} Bitset;

size_t bitset_words(size_t nbits);
void   bitset_init(Bitset *b, uint64_t *words, size_t nbits);
void   bitset_set(Bitset *b, size_t i);
void   bitset_clear(Bitset *b, size_t i);
bool   bitset_test(const Bitset *b, size_t i);
void   bitset_set_all(Bitset *b);
size_t bitset_count(const Bitset *b);
size_t bitset_next_set(const Bitset *b, size_t from);
```

## DESCRIPTION

A set of bit positions `0 .. nbits-1` stored in an array of `uint64_t`.
**Bit *i* is bit `i % 64` of `words[i / 64]`**, where bit 0 is the least
significant (value 1). The final word may be partially used. Its bits at
positions `>= nbits` are **padding and must always stay 0**. The tests
inspect the words directly.

**bitset_words()** returns how many words *nbits* bits need, that is
⌈*nbits* / 64⌉. It must be correct for every `size_t`, including `SIZE_MAX`.

**bitset_init()** sets `b->words = words`, `b->nbits = nbits` and zeroes all
`bitset_words(nbits)` words. When *nbits* is 0, *words* may be NULL and
nothing is written.

**bitset_set()** and **bitset_clear()** set or clear bit *i*. If
`i >= nbits` they do nothing.

**bitset_test()** returns whether bit *i* is set; false if `i >= nbits`.

**bitset_set_all()** sets every bit `0 .. nbits-1` (and no padding bits).

**bitset_count()** returns how many bits are set.

**bitset_next_set()** returns the smallest set position `j` with
`from <= j < nbits`. If there is none, including when `from >= nbits`, it
returns *nbits*.

## EXAMPLES

```
uint64_t w[2];  bitset_init(&b, w, 70);    bitset_words(70) == 2
bitset_set(&b, 3);  bitset_set(&b, 64);  bitset_set(&b, 69);
w[0] == 0x8, w[1] == 0x21
bitset_count(&b)          -> 3
bitset_next_set(&b, 0)    -> 3
bitset_next_set(&b, 4)    -> 64
bitset_next_set(&b, 70)   -> 70      (none)
bitset_set(&b, 70)                   ignored: out of range
bitset_set_all(&b);  w[1] == 0x3f   (bits 64..69 only)
```

## CONSTRAINTS

- No allocation. Only touch `words[0 .. bitset_words(nbits)-1]`.
- No compiler builtins (`__builtin_popcountll`, `__builtin_ctzll`): the wasm
  compiler does not have them.
- **bitset_next_set()** must skip whole zero words instead of testing them
  bit by bit.
- `long` is 32 bits on the wasm target.
