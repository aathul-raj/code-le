#include <string.h>
#include "problem.h"

void trie_init(struct trie *t)
{
    /* your code here */
    t->used = 1;
}

bool trie_insert(struct trie *t, const char *word)
{
    /* your code here */
    (void)t; (void)word;
    return false;
}

size_t trie_count_prefix(const struct trie *t, const char *prefix)
{
    /* your code here */
    (void)t; (void)prefix;
    return 0;
}

void trie_lcp(const struct trie *t, char *out)
{
    /* your code here */
    (void)t;
    out[0] = '\0';
}
