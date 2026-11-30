/* Bug: trie_lcp only looks at the number of children, forgetting that a word
   may end at a node that has a single child. For {"car", "cart"} it returns
   "cart". */
#include <string.h>
#include "problem.h"

static void clear_node(struct trie_node *n)
{
    memset(n->child, 0, sizeof n->child);
    n->count = 0;
    n->end = false;
}

void trie_init(struct trie *t)
{
    t->used = 1;
    clear_node(&t->node[0]);
}

bool trie_insert(struct trie *t, const char *word)
{
    int32_t cur = 0;
    size_t i, len = strlen(word), have = 0;
    while (have < len && t->node[cur].child[word[have] - 'a'] != 0)
        cur = t->node[cur].child[word[have++] - 'a'];
    if (have == len && t->node[cur].end)
        return true;
    if (len - have > (size_t)(TRIE_MAX_NODES - t->used))
        return false;
    cur = 0;
    t->node[0].count++;
    for (i = 0; i < len; i++) {
        int c = word[i] - 'a';
        if (t->node[cur].child[c] == 0) {
            int32_t fresh = t->used++;
            clear_node(&t->node[fresh]);
            t->node[cur].child[c] = fresh;
        }
        cur = t->node[cur].child[c];
        t->node[cur].count++;
    }
    t->node[cur].end = true;
    return true;
}

size_t trie_count_prefix(const struct trie *t, const char *prefix)
{
    int32_t cur = 0;
    for (; *prefix; prefix++) {
        cur = t->node[cur].child[*prefix - 'a'];
        if (cur == 0)
            return 0;
    }
    return (size_t)t->node[cur].count;
}

void trie_lcp(const struct trie *t, char *out)
{
    int32_t cur = 0;
    size_t n = 0;
    for (;;) {
        int c, only = -1, kids = 0;
        for (c = 0; c < 26; c++)
            if (t->node[cur].child[c]) { only = c; kids++; }
        if (kids != 1)
            break;
        out[n++] = (char)('a' + only);
        cur = t->node[cur].child[only];
    }
    out[n] = '\0';
}
