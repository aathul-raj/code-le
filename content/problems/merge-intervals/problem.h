#ifndef MERGE_INTERVALS_H
#define MERGE_INTERVALS_H
#include <stddef.h>

/* A closed interval [lo, hi] of ints. Always lo <= hi. */
struct interval {
    int lo;
    int hi;
};

size_t merge_intervals(struct interval *v, size_t n);

#endif
