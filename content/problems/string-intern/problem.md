---
title: intern
summary: a string interning table with FNV-1a, linear probing and resizing
kind: fn
introduces: [hash-tables]
reviews: [heap, bitwise, strings, invariants, conversions]
rating: 2100
minutes: 30
refs: [malloc, stdint.h]
reading:
  - { title: "Ben Hoyt: How to implement a hash table (in C)", url: "https://benhoyt.com/writings/hash-table-in-c/" }
takeaway: "A hash table is an array plus a rule for where each key lives: keep the load factor bounded, probe until you find the key or an empty slot, and on growth re-insert every key, because home slots depend on the capacity."
---

## SYNOPSIS

```c
#include "problem.h"

typedef struct {
    const char **slots;  /* cap entries, NULL = empty; owned (calloc/free) */
    size_t cap;          /* a power of two */
    size_t count;        /* strings stored */
    char *pool;          /* caller's byte arena that holds the copies */
    size_t pool_cap;
    size_t pool_used;
} InternTable;

uint32_t    fnv1a(const char *s);
int         intern_init(InternTable *t, char *pool, size_t pool_cap);
const char *intern(InternTable *t, const char *s);
const char *intern_lookup(const InternTable *t, const char *s);
void        intern_free(InternTable *t);
```

## DESCRIPTION

**Interning** keeps one canonical copy of each distinct string, so equal
strings can afterwards be compared by pointer. The copies live in a byte
pool supplied by the caller; the table of slots is a hash table with
**open addressing and linear probing**.

**fnv1a()** returns the 32-bit FNV-1a hash of the bytes of *s* (not
including the NUL): start with `h = 2166136261`; for each byte `c` (as
`unsigned char`), do `h ^= c` and then `h *= 16777619`, all in `uint32_t`.

**intern_init()** allocates 8 slots with `calloc` (`cap = 8`, `count = 0`)
and records the pool with `pool_used = 0`. Returns 0, or -1 if `calloc`
fails.

**intern()** returns the canonical copy of *s*:

1. If a string equal to *s* (by `strcmp`) is stored, return that pointer.
   **This works even when the pool is full.**
2. Otherwise *s* needs `strlen(s) + 1` bytes in the pool. If
   `pool_cap - pool_used` is smaller, return NULL and change nothing.
3. If `(count + 1) * 10 > cap * 7` (inserting would push the load factor
   above 70%), **grow first**: allocate `2 * cap` slots, re-insert every
   stored pointer by probing from its home slot in the new table, and free
   the old array. If the allocation fails, return NULL and change nothing.
4. Copy *s* including its NUL to `pool + pool_used`, add its size to
   `pool_used`, store the copy's address in the first empty slot found by
   probing, increment `count`, and return the copy.

A string's **home slot** is `fnv1a(s) & (cap - 1)`. Probing tries the home
slot, then the next one, wrapping from `cap - 1` to 0, until it finds an
empty slot or a match.

**intern_lookup()** returns the canonical copy of *s*, or NULL if *s* was
never interned. It never inserts.

**intern_free()** frees the slot array and sets `slots = NULL`,
`cap = count = 0`. The pool is not touched.

Returned pointers are **stable**: they point into the pool, so they stay
valid and keep their value when the table grows.

## RETURN VALUE

**intern()** returns the canonical copy, or NULL when the pool lacks space
or growing fails. **intern_lookup()** returns the copy or NULL.

## EXAMPLES

```
static char pool[64];
intern_init(&t, pool, 64);
fnv1a("")          -> 0x811c9dc5      fnv1a("a") -> 0xe40c292c
fnv1a("foobar")    -> 0xbf9cf968
p = intern(&t, "cat")     -> pool + 0       pool_used = 4
q = intern(&t, "dog")     -> pool + 4       pool_used = 8
char buf[] = "cat";
intern(&t, buf)           -> p              (same pointer, buf != p)
intern_lookup(&t, "cow")  -> NULL

after 5 distinct strings cap is 8; the 6th makes it 16 (6*10 > 8*7)
```

## CONSTRAINTS

- Copies are packed back to back in the pool in insertion order. Never write
  outside `pool[0 .. pool_cap-1]`.
- The tests check that every stored string can be found by probing from its
  home slot with no empty slot in between, so a table that was not re-hashed
  on growth fails.
- Use `calloc`/`free` for the slot array only. The empty string is a valid
  string to intern.
