---
title: trie
summary: a fixed-pool prefix tree with prefix counts and longest common prefix
kind: fn
topics: [data-structures, strings]
difficulty: 3
minutes: 25
refs: []
---

## SYNOPSIS

```c
#include "problem.h"

#define TRIE_MAX_NODES 512   /* including the root */
#define TRIE_MAX_WORD  63    /* longest word or prefix, in letters */

struct trie_node {
    int32_t child[26];   /* child for 'a' + i, or 0 for none (the root is node 0) */
    int32_t count;       /* number of stored words in this subtree */
    bool end;            /* a stored word ends exactly here */
};

struct trie {
    int32_t used;        /* nodes in use: node[0] .. node[used - 1] */
    struct trie_node node[TRIE_MAX_NODES];
};

void   trie_init(struct trie *t);
bool   trie_insert(struct trie *t, const char *word);
size_t trie_count_prefix(const struct trie *t, const char *prefix);
void   trie_lcp(const struct trie *t, char *out);
```

## DESCRIPTION

A trie stores a **set** of words made of lowercase letters `a`-`z`. Each
node is one prefix; the root is the empty prefix. All nodes live in the
fixed array `t->node`, so nothing is allocated. The struct layout above is
fixed (it is in `problem.h`), and the comments describe the intended use of
each field. The tests only call the four functions, so how you use the
fields is up to you.

**trie_init()** makes *t* an empty trie. *t* may contain garbage beforehand.
Do not assume any of it is zero.

**trie_insert()** adds *word* to the set. Words are 0 to `TRIE_MAX_WORD`
letters long, and **the empty word `""` is a valid word**. Inserting a word
that is already present changes nothing and returns **true**. If storing the
word needs more new nodes than the pool has left, the insert fails, returns
**false**, and leaves the trie **exactly as it was**, as if it had never
been called. A later, smaller insert may still succeed.

**trie_count_prefix()** returns how many stored words start with *prefix*
(0 to `TRIE_MAX_WORD` letters). A word counts as starting with itself, and
every word starts with `""`.

**trie_lcp()** writes to *out* the longest common prefix of all stored
words, as a NUL-terminated string. It is `""` when the set is empty. *out*
has room for `TRIE_MAX_WORD + 1` bytes.

All strings passed in contain only `a`-`z`.

## RETURN VALUE

**trie_insert()** returns true on success (including duplicates) and false
when the pool is exhausted. **trie_count_prefix()** returns the count.

## EXAMPLES

```
insert "car", "cart", "care", "dog"
count_prefix("car")  -> 3        count_prefix("ca")  -> 3
count_prefix("cart") -> 1        count_prefix("")    -> 4
count_prefix("cars") -> 0

set {"flower", "flow", "flight"}  lcp -> "fl"
set {"car", "cart"}               lcp -> "car"    (not "cart")
set {"same"}                      lcp -> "same"
set {"", "abc"}                   lcp -> ""
```

## CONSTRAINTS

- Each node stands for one non-empty prefix of some stored word (plus the
  root), so a word of length *L* needs one new node per letter beyond the
  longest prefix of it that is already in the trie. With 512 nodes, the pool
  holds 511 letters' worth of new prefixes.
- No allocation, and no static storage outside *t*.
