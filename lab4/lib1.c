int gcd(int a, int b)
{
    while (b != 0) {
        int r = a % b;
        a = b;
        b = r;
    }
    return a;
}

char *convert(int x)
{
    static char buf[34];
    char *p = buf + sizeof(buf) - 1;
    unsigned int n = x;
    if (x < 0) n = -n;

    do {
        *--p = '0' + n % 2;
        n /= 2;
    } while (n != 0);

    if (x < 0) *--p = '-';
    return p;
}
