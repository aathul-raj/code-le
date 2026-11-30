#ifndef TOPO_SORT_H
#define TOPO_SORT_H

#define TOPO_MAX_N 1000  /* nodes */
#define TOPO_MAX_M 20000 /* edges */

/* from must come before to */
struct edge {
    int from;
    int to;
};

int topo_sort(int n, const struct edge *e, int m, int *order);

#endif
