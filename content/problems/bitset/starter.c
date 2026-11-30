#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "problem.h"

size_t bitset_words(size_t nbits)
{
    (void)nbits;
    return 0;
}

void bitset_init(Bitset *b, uint64_t *words, size_t nbits)
{
    b->words = words;
    b->nbits = nbits;
}

void bitset_set(Bitset *b, size_t i)    { (void)b; (void)i; }
void bitset_clear(Bitset *b, size_t i)  { (void)b; (void)i; }
bool bitset_test(const Bitset *b, size_t i) { (void)b; (void)i; return false; }
void bitset_set_all(Bitset *b)          { (void)b; }
size_t bitset_count(const Bitset *b)    { (void)b; return 0; }

size_t bitset_next_set(const Bitset *b, size_t from)
{
    (void)from;
    return b->nbits;
}
