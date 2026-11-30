#include <stdlib.h>

/* Iterative depth-first fill with an explicit stack of cell indices.
   A cell is recolored when it is pushed, so it can be pushed at most once,
   and w*h entries are always enough. */
size_t flood_fill(char *grid, int w, int h, int x, int y, char fill)
{
    size_t n, top = 0, changed = 0;
    size_t *stack;
    char old;

    if (w <= 0 || h <= 0 || x < 0 || y < 0 || x >= w || y >= h)
        return 0;
    old = grid[(size_t)y * (size_t)w + (size_t)x];
    if (old == fill)
        return 0; /* nothing would change, and the "visited" mark is useless */

    n = (size_t)w * (size_t)h;
    stack = malloc(n * sizeof *stack);
    if (!stack)
        return 0;

    grid[(size_t)y * (size_t)w + (size_t)x] = fill;
    stack[top++] = (size_t)y * (size_t)w + (size_t)x;
    while (top > 0) {
        size_t i = stack[--top];
        size_t cx = i % (size_t)w;
        changed++;
        if (cx > 0 && grid[i - 1] == old) { grid[i - 1] = fill; stack[top++] = i - 1; }
        if (cx + 1 < (size_t)w && grid[i + 1] == old) { grid[i + 1] = fill; stack[top++] = i + 1; }
        if (i >= (size_t)w && grid[i - (size_t)w] == old) { grid[i - (size_t)w] = fill; stack[top++] = i - (size_t)w; }
        if (i + (size_t)w < n && grid[i + (size_t)w] == old) { grid[i + (size_t)w] = fill; stack[top++] = i + (size_t)w; }
    }
    free(stack);
    return changed;
}
