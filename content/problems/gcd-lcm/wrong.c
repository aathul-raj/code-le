/* Multiplies before dividing: a * b overflows even though the lcm fits. */
int gcd(int a, int b)
{
    if (a < 0) a = -a;
    if (b < 0) b = -b;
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
    return a * b / gcd(a, b);
}
