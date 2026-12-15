### Operators that work on bits

These treat an integer as a row of bits and work on every position at once:

```
a & b    AND: 1 where both are 1         0b1100 & 0b1010 == 0b1000
a | b    OR:  1 where either is 1        0b1100 | 0b1010 == 0b1110
a ^ b    XOR: 1 where they differ        0b1100 ^ 0b1010 == 0b0110
~a       NOT: every bit flipped
a << k   shift left by k: multiply by 2^k, zeros come in from the right
a >> k   shift right by k: divide by 2^k, for unsigned a
```

Bit 0 is the least significant bit, worth 1, and bit *k* is worth 2^k. Write
bit patterns in hex: each hex digit is exactly four bits, so `0xF0` is
`1111 0000`.

**Use unsigned types for bit work.** Shifting a negative number left is
undefined, and shifting it right is implementation-defined. And for **any**
type, shifting by a negative amount, or by **at least the width of the
type**, is undefined. `x << 32` on a `uint32_t` isn't 0, it's undefined:
WebAssembly and x86 both quietly use `32 % 32 = 0` and give back *x*.

### The three idioms

With `mask = (T)1 << k`, a value with only bit *k* set:

```c
x |=  mask;         /* set bit k   */
x &= ~mask;         /* clear bit k */
(x & mask) != 0     /* test bit k  */
x ^=  mask;         /* flip bit k  */
```

A mask of the **low *k* bits** is `((T)1 << k) - 1`, valid for `0 <= k <`
width: for example `(1 << 3) - 1` is `0b111`. And `x & (x - 1)` clears the
lowest set bit of *x*, a trick you'll use for counting.

### The type of the 1

`1 << 40` shifts an `int`, which is 32 bits, so it's undefined. The constant
has to have the wide type **before** the shift, according to the
"operands decide" rule:

```c
(uint64_t)1 << 40      /* right, everywhere */
1UL << 40              /* right on 64-bit Linux, wrong here: unsigned long is 32 bits */
1ULL << 40             /* right: unsigned long long is at least 64 bits */
```

### Worked example: permission flags in one byte

Unix file permissions pack nine yes/no flags into bits:

```c
enum { P_READ = 1 << 2, P_WRITE = 1 << 1, P_EXEC = 1 << 0 };

uint8_t perms = P_READ | P_WRITE;        /* rw- : 0b110 */
perms |= P_EXEC;                         /* rwx : 0b111 */
perms &= (uint8_t)~P_WRITE;              /* r-x : 0b101 */
int can_write = (perms & P_WRITE) != 0;  /* 0 */
```

### Arrays of words

A bit set bigger than one word spreads its bits over an array. Bit *i* lives
in word `i / 64`, at position `i % 64` inside it. The number of words for
*n* bits is ⌈n / 64⌉. The textbook `(n + 63) / 64` **wraps** when *n* is near
the maximum of its type, while `n / 64 + (n % 64 != 0)` never does.

When *n* isn't a multiple of 64, the top bits of the last word are unused
**padding**. Decide on an invariant for them (for example, "padding bits are
always 0") and keep it in every operation. Then whole-word operations, such
as counting all set bits, can treat every word the same way.
