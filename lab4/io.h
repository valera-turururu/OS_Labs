#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void print_line(const char *s)
{
    write(1, s, strlen(s));
    write(1, "\n", 1);
}

static void print_number(int n)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", n);
    print_line(buf);
}

static int number(char *s, int *value)
{
    if (!s) return 0;
    char *end;
    long n = strtol(s, &end, 10);
    if (*end || n < INT_MIN || n > INT_MAX) return 0;
    *value = n;
    return 1;
}

static int command(int *a, int *b)
{
    char line[128], c;
    const char *sep = " \t\r";

    for (;;) {
        int len = 0;
        ssize_t r;
        while ((r = read(0, &c, 1)) > 0 && c != '\n') {
            if (len < 127) line[len++] = c;
        }
        if (r < 0) exit(1);
        if (r == 0 && len == 0) return -1;
        line[len] = '\0';

        char *cmd = strtok(line, sep);
        if (!cmd) continue;
        char *x = strtok(NULL, sep);
        char *y = strtok(NULL, sep);

        if (len < 127 && !strtok(NULL, sep)) {
            if (!strcmp(cmd, "0") && !x) return 0;
            if (!strcmp(cmd, "1") && number(x, a) && number(y, b)
                && *a > 0 && *b > 0) return 1;
            if (!strcmp(cmd, "2") && number(x, a) && !y) return 2;
        }
        print_line("Invalid command");
    }
}
