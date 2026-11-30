#ifndef TRIE_H
#define TRIE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TRIE_MAX_NODES 512 /* including the root */
#define TRIE_MAX_WORD 63   /* longest word or prefix, in letters */

struct trie_node {
    int32_t child[26]; /* child for 'a' + i, or 0 for none (the root is node 0) */
    int32_t count;     /* number of stored words in this subtree */
    bool end;          /* a stored word ends exactly here */
};

struct trie {
    int32_t used; /* nodes in use: node[0] .. node[used - 1] */
    struct trie_node node[TRIE_MAX_NODES];
};

void trie_init(struct trie *t);
bool trie_insert(struct trie *t, const char *word);
size_t trie_count_prefix(const struct trie *t, const char *prefix);
void trie_lcp(const struct trie *t, char *out);

#endif
