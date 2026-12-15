### Finding things in O(1)

An array lets you jump straight to element *i*. A **hash table** extends
that to keys that aren't small integers, like strings: a **hash function**
turns the key into a number, and the number, reduced to the table's size,
picks a **slot**. Lookups then take a constant number of steps on average,
however many keys there are.

```
"cat" --hash--> 0x9e3c1a2d --& 7--> slot 5
"dog" --hash--> 0x5b10c873 --& 7--> slot 3
```

A good hash function spreads similar keys (`"key1"`, `"key2"`) across
unrelated slots. **FNV-1a** is a tiny one: XOR each byte in, then multiply by
a prime that scatters the bits upward. Unsigned overflow wraps, which is
defined and exactly what's wanted here.

### Collisions and linear probing

Two keys will eventually want the same slot: a **collision**. With **open
addressing**, every key lives in the slot array itself, and a key whose
home slot is taken goes into the next free slot, wrapping around at the end.
That's **linear probing**. To find a key, start at its home slot and walk
forward until you see either the key (found) or an **empty slot** (absent:
had it been inserted, it would be there or earlier). This only works while
the table is never completely full.

Worked example, a related task: a set of non-zero `uint32_t` keys in a fixed
table of 16 slots, where 0 marks an empty slot.

```c
#define CAP 16                               /* a power of two */
static uint32_t slots[CAP];                  /* 0 = empty */

static size_t probe(uint32_t key)
{
    size_t i = (key * 2654435761u) & (CAP - 1);   /* multiplicative hash */
    while (slots[i] != 0 && slots[i] != key)
        i = (i + 1) & (CAP - 1);                  /* next slot, wrapping */
    return i;                                     /* key's slot, or where it would go */
}

bool set_has(uint32_t key) { return slots[probe(key)] == key; }
void set_add(uint32_t key) { slots[probe(key)] = key; }   /* caller keeps it under 70% full */
```

One `probe` helper serves both lookup and insertion: it returns the key's
slot if the key is present, and otherwise the empty slot where it belongs.

### Load factor and growth

As the table fills, probe runs get longer. With linear probing, performance
is good below about 70% full and degrades sharply after that. So track the
**load factor** `count / cap` and grow before it passes the limit. Test it
in integers: `count * 10 > cap * 7`.

Growing **isn't copying**. A key's home slot is `hash & (cap - 1)`, which
depends on *cap*. After doubling, most keys have different home slots, and a
key copied to its old index sits where no probe will ever look. Allocate the
new array empty and **re-insert** every key, probing with the new mask. The
work is O(n), but doubling makes it rare, so insertion stays amortised O(1).

### Interning

To **intern** a string is to keep one canonical copy of each distinct value,
so that equal strings can afterwards be compared with `==` on pointers,
which is one instruction instead of a `strcmp`. Compilers intern identifiers,
and language runtimes intern symbols. The table maps each string to its
canonical copy, and the copies must never move, so callers can hold on to
the pointers.
