int floor_div(int a, int b)
{
    int q = a / b;
    int r = a % b;
    /* Truncation rounded toward zero. That differs from rounding down exactly
       when there is a remainder and the true quotient is negative, which is
       when the remainder and the divisor have opposite signs. */
    if (r != 0 && (r < 0) != (b < 0))
        q = q - 1;
    return q;
}

int floor_mod(int a, int b)
{
    int r = a % b;
    if (r != 0 && (r < 0) != (b < 0))
        r = r + b;
    return r;
}

int clock_add(int hour, int delta)
{
    /* |hour + delta| <= 1000000023, so the sum itself can't overflow. */
    return floor_mod(hour + delta, 24);
}
