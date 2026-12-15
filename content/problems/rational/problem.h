#ifndef RATIONAL_H
#define RATIONAL_H

struct frac {
    int num;   /* numerator */
    int den;   /* denominator: always > 0 in a normalised fraction */
};

struct frac frac_make(int num, int den);
void        frac_reduce(struct frac *f);
struct frac frac_add(struct frac a, struct frac b);
struct frac frac_mul(struct frac a, struct frac b);
int         frac_cmp(struct frac a, struct frac b);

#endif
