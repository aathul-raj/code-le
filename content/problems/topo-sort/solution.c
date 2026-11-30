#include <stdlib.h>
#include "problem.h"

/* Kahn's algorithm with "smallest ready node first".
   Edges are bucketed by source (counting sort into CSR form) so each node's
   out-edges can be walked in O(out-degree). The ready set is a boolean array
   scanned for its minimum, which is O(n) per step and O(n^2) total. */
int topo_sort(int n, const struct edge *e, int m, int *order)
{
    static int indeg[TOPO_MAX_N], start[TOPO_MAX_N + 1], adj[TOPO_MAX_M];
    static unsigned char ready[TOPO_MAX_N];
    int i, k, placed = 0;

    for (i = 0; i <= n; i++) start[i] = 0;
    for (i = 0; i < n; i++) { indeg[i] = 0; ready[i] = 0; }

    /* CSR: start[v] .. start[v+1]-1 index the targets of v's edges. */
    for (k = 0; k < m; k++) {
        start[e[k].from + 1]++;
        indeg[e[k].to]++; /* duplicates counted, and removed, once per copy */
    }
    for (i = 0; i < n; i++) start[i + 1] += start[i];
    {
        static int fill[TOPO_MAX_N];
        for (i = 0; i < n; i++) fill[i] = start[i];
        for (k = 0; k < m; k++) adj[fill[e[k].from]++] = e[k].to;
    }

    for (i = 0; i < n; i++)
        if (indeg[i] == 0) ready[i] = 1;

    while (placed < n) {
        int v = -1;
        for (i = 0; i < n; i++)
            if (ready[i]) { v = i; break; }
        if (v < 0)
            return -1; /* nodes remain but none is ready: they sit on or behind a cycle */
        ready[v] = 0;
        order[placed++] = v;
        for (k = start[v]; k < start[v + 1]; k++)
            if (--indeg[adj[k]] == 0)
                ready[adj[k]] = 1;
    }
    return n;
}
