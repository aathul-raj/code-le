/* Bug: builds the mask with 1UL. unsigned long is 64 bits on most desktop
   systems but 32 bits on wasm32 (and Windows), so bits 32..63 of each word
   land in the wrong place. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "problem.h"

/* (nbits + 63) / 64 would overflow for nbits near SIZE_MAX. */
size_t bitset_words(size_t nbits)
{
    return nbits / 64 + (nbits % 64 != 0);
}

static uint64_t bit(size_t i)
{
    return 1UL << (i % 64);
}

void bitset_init(Bitset *b, uint64_t *words, size_t nbits)
{
    size_t i, n = bitset_words(nbits);
    b->words = words;
    b->nbits = nbits;
    for (i = 0; i < n; i++)
        words[i] = 0;
}

void bitset_set(Bitset *b, size_t i)
{
    if (i < b->nbits)
        b->words[i / 64] |= bit(i);
}

void bitset_clear(Bitset *b, size_t i)
{
    if (i < b->nbits)
        b->words[i / 64] &= ~bit(i);
}

bool bitset_test(const Bitset *b, size_t i)
{
    return i < b->nbits && (b->words[i / 64] & bit(i)) != 0;
}

void bitset_set_all(Bitset *b)
{
    size_t i, n = bitset_words(b->nbits);
    for (i = 0; i < n; i++)
        b->words[i] = UINT64_MAX;
    /* Clear the padding in a partial final word. */
    if (b->nbits % 64)
        b->words[n - 1] = bit(b->nbits) - 1;
}

/* SWAR popcount: add bits in pairs, then nibbles, then sum the bytes. */
static unsigned popcount64(uint64_t x)
{
    x = x - ((x >> 1) & 0x5555555555555555ull);
    x = (x & 0x3333333333333333ull) + ((x >> 2) & 0x3333333333333333ull);
    x = (x + (x >> 4)) & 0x0f0f0f0f0f0f0f0full;
    return (unsigned)((x * 0x0101010101010101ull) >> 56);
}

size_t bitset_count(const Bitset *b)
{
    size_t i, n = bitset_words(b->nbits), c = 0;
    for (i = 0; i < n; i++)
        c += popcount64(b->words[i]);
    return c;
}

/* Index of the lowest set bit of a nonzero word. */
static unsigned ctz64(uint64_t x)
{
    unsigned n = 0;
    if ((x & 0xffffffffu) == 0) { n += 32; x >>= 32; }
    if ((x & 0xffffu) == 0)     { n += 16; x >>= 16; }
    if ((x & 0xffu) == 0)       { n += 8;  x >>= 8; }
    if ((x & 0xfu) == 0)        { n += 4;  x >>= 4; }
    if ((x & 0x3u) == 0)        { n += 2;  x >>= 2; }
    if ((x & 0x1u) == 0)        { n += 1; }
    return n;
}

size_t bitset_next_set(const Bitset *b, size_t from)
{
    size_t w, n = bitset_words(b->nbits);
    uint64_t word;

    if (from >= b->nbits)
        return b->nbits;
    w = from / 64;
    /* Mask off the bits below from in the first word. */
    word = b->words[w] & ~(bit(from) - 1);
    for (;;) {
        if (word)
            return w * 64 + ctz64(word);   /* padding is 0, so this is < nbits */
        if (++w == n)
            return b->nbits;
        word = b->words[w];
    }
}
