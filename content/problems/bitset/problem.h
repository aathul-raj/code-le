#ifndef BITSET_H
#define BITSET_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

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

#endif
