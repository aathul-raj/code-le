### No single structure does everything

Each basic data structure is fast at some questions and slow at others:

| question | array | hash table | linked list |
|---|---|---|---|
| element *i* | O(1) | | O(n) |
| is key *k* present? | O(n) | O(1) | O(n) |
| remove a known element | O(n) | O(1) | O(1) (doubly linked) |
| oldest / newest | | | O(1) at the ends |

When a problem needs several of these questions answered fast, the standard
move is a **composite**: put the same elements into *several* structures at
once, each indexing them a different way. Each element carries the links
for every structure it's in, as with intrusive lists, and every operation
updates **all** of them, which is the invariant that makes the composite
correct.

### Worked example: a set with O(1) random choice

A related task: a set of small integer keys (0 to 999) supporting insert,
remove and "pick a random member", all in O(1). An array gives random choice
(pick a random index), and a direct lookup table from key to array position
gives membership and removal:

```c
struct rset {
    int items[1000];   /* the members, densely packed in items[0 .. n-1] */
    int pos[1000];     /* pos[k] = index of k in items, or -1 */
    int n;
};

void rset_init(struct rset *s)
{
    s->n = 0;
    for (int k = 0; k < 1000; k++) s->pos[k] = -1;
}

void rset_insert(struct rset *s, int k)
{
    if (s->pos[k] != -1) return;
    s->pos[k] = s->n;
    s->items[s->n++] = k;
}

void rset_remove(struct rset *s, int k)
{
    int i = s->pos[k];
    if (i == -1) return;
    int last = s->items[--s->n];   /* move the last member into the hole */
    s->items[i] = last;
    s->pos[last] = i;              /* keep the other structure in sync... */
    s->pos[k] = -1;                /* ...including for the removed key */
}

int rset_random(const struct rset *s) { return s->items[rand() % s->n]; }   /* n > 0 */
```

The two structures point at each other: `items` holds keys, `pos` holds
indexes into `items`. Every operation updates both. The bug to watch for is
always the same one: an operation that changes one structure and forgets
the other, which usually shows up only in a particular order of operations
(here, removing the last element, where `last` and `k` are the same key:
the order of the final two assignments matters).

### Links as indexes

Entries kept in a fixed array can link to each other by **index** rather
than by pointer, with a sentinel like -1 for "none". Indexes are smaller than
pointers, survive copying the whole structure, and need no allocation.

### The LRU cache

A **least-recently-used** cache keeps at most *capacity* entries. When it's
full and a new key arrives, it evicts the entry that was used longest ago.
That needs two questions answered in O(1):

- **find entry by key**: a hash table;
- **find the least recently used entry, and move any entry to "most
  recent"**: a doubly linked list in recency order, most recent at one end.

Every entry is in both. A lookup that hits moves the entry to the front of
the list, and an eviction removes the tail entry from the list **and** from
its hash chain. Decide precisely which operations count as a "use" before you
write any code.

For the hash function on integer keys: `key % size` is negative for negative
keys in C. Convert to unsigned first, and mix the bits so that keys with
equal low bits don't all share a bucket. Multiplying by 2654435769
(2^32 divided by the golden ratio) and keeping the **high** bits is the
classic choice: `((uint32_t)key * 2654435769u) >> (32 - bits)`.
