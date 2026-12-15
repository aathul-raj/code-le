/* frac_add forgets to normalise its result. */
#include "problem.h"

static long long gcd_ll(long long a, long long b)
{
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b != 0) {
        long long r = a % b;
        a = b;
        b = r;
    }
    return a;
}

static struct frac norm(long long num, long long den)
{
    struct frac f;
    long long g;
    if (den < 0) {
        num = -num;
        den = -den;
    }
    g = gcd_ll(num, den);
    f.num = (int)(num / g);
    f.den = (int)(den / g);
    return f;
}

struct frac frac_make(int num, int den)
{
    return norm(num, den);
}

void frac_reduce(struct frac *f)
{
    *f = norm(f->num, f->den);
}

struct frac frac_add(struct frac a, struct frac b)
{
    struct frac r;
    r.num = (int)((long long)a.num * b.den + (long long)b.num * a.den);
    r.den = (int)((long long)a.den * b.den);
    return r;
}

struct frac frac_mul(struct frac a, struct frac b)
{
    return norm((long long)a.num * b.num, (long long)a.den * b.den);
}

int frac_cmp(struct frac a, struct frac b)
{
    long long l = (long long)a.num * b.den, r = (long long)b.num * a.den;
    return (l > r) - (l < r);
}
