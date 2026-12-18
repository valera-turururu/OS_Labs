#include "io.h"

int gcd(int a, int b);
char *convert(int x);

int main(void)
{
    int cmd, a, b;
    while ((cmd = command(&a, &b)) != -1) {
        if (cmd == 1) print_number(gcd(a, b));
        else if (cmd == 2) print_line(convert(a));
    }
    return 0;
}
