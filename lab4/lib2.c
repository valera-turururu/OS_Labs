int gcd(int a, int b)
{
    int d = a < b ? a : b;
    while (a % d != 0 || b % d != 0)
        d--;
    return d;
}

char *convert(int x)
{
    static char buf[34];
    char *p = buf + sizeof(buf) - 1;
    unsigned int n = x;
    if (x < 0) n = -n;

    do {
        *--p = '0' + n % 3;
        n /= 3;
    } while (n != 0);

    if (x < 0) *--p = '-';
    return p;
}
