#ifndef BRESENHAM_H
#define BRESENHAM_H
#include <stddef.h>

struct point {
    int x;
    int y;
};

size_t bresenham(int x0, int y0, int x1, int y1, struct point *out, size_t cap);

#endif
