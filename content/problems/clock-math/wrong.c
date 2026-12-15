/* Fixes negative dividends but forgets that the divisor can be negative too. */
int floor_div(int a, int b)
{
    int q = a / b;
    if (a % b < 0)
        q = q - 1;
    return q;
}

int floor_mod(int a, int b)
{
    int r = a % b;
    if (r < 0)
        r = r + b;
    return r;
}

int clock_add(int hour, int delta)
{
    return floor_mod(hour + delta, 24);
}
