---
title: lru cache
summary: an O(1) least-recently-used cache from a hash table and a linked list
kind: fn
introduces: [composite-structures]
reviews: [hash-tables, linked-lists, invariants, structs]
rating: 2350
minutes: 30
refs: [stdint.h]
reading:
  - { title: "Wikipedia: cache replacement policies (LRU)", url: "https://en.wikipedia.org/wiki/Cache_replacement_policies#Least_recently_used_(LRU)" }
takeaway: "When no single structure answers every query fast, thread the same entries through several (a hash table for lookup, a list for order) and update all of them in every operation that changes the state."
---

## SYNOPSIS

```c
#include "problem.h"

#define LRU_CAP_MAX  256   /* largest capacity */
#define LRU_NBUCKETS 512   /* hash buckets, a power of two */
#define LRU_NIL      (-1)  /* "no entry" in any index field */

struct lru_entry {
    int32_t key, value;
    int32_t prev;    /* recency list: more recently used neighbour, or LRU_NIL */
    int32_t next;    /* recency list: less recently used neighbour, or LRU_NIL */
    int32_t chain;   /* next entry in the same hash bucket, or LRU_NIL */
};

struct lru {
    int32_t capacity;               /* 1 .. LRU_CAP_MAX */
    int32_t count;                  /* entries in use: e[0] .. e[count - 1] */
    int32_t head, tail;             /* most / least recently used, or LRU_NIL */
    int32_t bucket[LRU_NBUCKETS];   /* first entry of each hash chain */
    struct lru_entry e[LRU_CAP_MAX];
};

void    lru_init(struct lru *c, int32_t capacity);
bool    lru_get(struct lru *c, int32_t key, int32_t *value);
void    lru_put(struct lru *c, int32_t key, int32_t value);
int32_t lru_order(const struct lru *c, int32_t *keys);
```

## DESCRIPTION

An LRU cache maps `int32_t` keys to `int32_t` values and holds at most
*capacity* entries. When it is full and a new key arrives, the entry that was
**used least recently** is evicted. An entry is *used* when it is inserted,
updated by **lru_put()**, or found by **lru_get()**.

The struct is fixed (it is in `problem.h`) and needs no allocation: `e` is a
pool of entries linked by index, `bucket` heads the hash chains, and
`head`/`tail` are the ends of a doubly linked recency list. The comments
describe the intended use; the tests only call the four functions.

**lru_init()** makes *c* an empty cache with the given *capacity*
(`1 <= capacity <= LRU_CAP_MAX`). *c* may hold garbage beforehand.

**lru_get()** looks up *key*. If present, it stores the value in *\*value*,
marks the entry most recently used, and returns **true**. Otherwise it
returns **false** and changes nothing, including *\*value*.

**lru_put()** sets *key* to *value*.

- If *key* is present, its value is replaced and it becomes the **most
  recently used** entry. Nothing is evicted.
- Otherwise, if the cache is full, the least recently used entry is removed
  first. Then *key* is added as the most recently used entry.

**lru_order()** writes the keys currently cached to *keys*, from most to
least recently used, and returns how many there are. It does not count as a
use. *keys* has room for *capacity* entries.

Keys are **any** `int32_t`, including negative numbers and `INT32_MIN`.

## RETURN VALUE

**lru_get()** returns whether *key* was found. **lru_order()** returns the
number of cached entries.

## EXAMPLES

```
lru_init(c, 2)
lru_put(c, 1, 10)       order: 1
lru_put(c, 2, 20)       order: 2 1
lru_get(c, 1, &v)       -> true, v = 10     order: 1 2
lru_put(c, 3, 30)       evicts 2            order: 3 1
lru_get(c, 2, &v)       -> false
lru_put(c, 1, 11)       update, no eviction order: 1 3
lru_put(c, 4, 40)       evicts 3            order: 4 1
```

## CONSTRAINTS

- **lru_get()** and **lru_put()** must run in O(1) average time: no scanning
  all entries. **lru_order()** may take O(count).
- No allocation and no static storage: all state lives in *\*c*. Tests use
  several caches at once.
- Entries are never removed except by eviction, so the evicted entry's slot
  can be reused for the new key.
