int gcd(int a, int b)
{
    /* Inputs are never INT_MIN, so negating is safe. */
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    /* invariant: gcd(a, b) == gcd of the original pair. b shrinks every pass. */
    while (b != 0) {
        int r = a % b;
        a = b;
        b = r;
    }
    return a;
}

int lcm(int a, int b)
{
    if (a == 0 || b == 0)
        return 0;
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    /* Divide first: a / gcd is exact, and the result is the lcm, which fits. */
    return a / gcd(a, b) * b;
}
