/* Plain Kahn's algorithm with a FIFO queue. It produces a valid topological
   order and detects cycles, but not the lexicographically smallest order:
   a newly freed small node waits behind larger nodes already in the queue. */
#include <stdlib.h>
#include "problem.h"

int topo_sort(int n, const struct edge *e, int m, int *order)
{
    static int indeg[TOPO_MAX_N], queue[TOPO_MAX_N];
    int i, k, head = 0, tail = 0;

    for (i = 0; i < n; i++) indeg[i] = 0;
    for (k = 0; k < m; k++) indeg[e[k].to]++;
    for (i = 0; i < n; i++)
        if (indeg[i] == 0) queue[tail++] = i;
    while (head < tail) {
        int v = queue[head++];
        order[head - 1] = v;
        for (k = 0; k < m; k++)
            if (e[k].from == v && --indeg[e[k].to] == 0)
                queue[tail++] = e[k].to;
    }
    return tail == n ? n : -1;
}
