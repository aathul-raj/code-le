#include "problem.h"

struct frac frac_make(int num, int den)
{
    struct frac f = {num, den};
    /* your code here */
    return f;
}

void frac_reduce(struct frac *f)
{
    /* your code here */
    (void)f;
}

struct frac frac_add(struct frac a, struct frac b)
{
    /* your code here */
    (void)b;
    return a;
}

struct frac frac_mul(struct frac a, struct frac b)
{
    /* your code here */
    (void)b;
    return a;
}

int frac_cmp(struct frac a, struct frac b)
{
    /* your code here */
    (void)a; (void)b;
    return 0;
}
