/* Bug: updates the board in place, so cells later in the scan see
   neighbours that have already moved to the next generation. */
#include <stdio.h>

#define MAX 100

static char grid[MAX][MAX + 1];

int main(void)
{
    int w, h, n, x, y, g;

    if (scanf("%d %d %d", &w, &h, &n) != 3)
        return 0;
    for (y = 0; y < h; y++)
        if (scanf("%100s", grid[y]) != 1)
            return 0;

    for (g = 0; g < n; g++)
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++) {
                int dx, dy, live = 0;
                for (dy = -1; dy <= 1; dy++)
                    for (dx = -1; dx <= 1; dx++) {
                        int nx = (x + dx + w) % w, ny = (y + dy + h) % h;
                        if ((dx || dy) && grid[ny][nx] == '#')
                            live++;
                    }
                grid[y][x] = live == 3 || (live == 2 && grid[y][x] == '#') ? '#' : '.';
            }
    for (y = 0; y < h; y++)
        puts(grid[y]);
    return 0;
}
