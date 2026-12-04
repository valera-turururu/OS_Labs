#include <fcntl.h>
#include <limits.h>
#include "io.h"
 
static int space(int c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}
 
static int read_number(int *c, int *value)
{
    int negative = *c == '-';
    if (negative || *c == '+') *c = read_byte(STDIN_FILENO);
    if (*c < '0' || *c > '9') return -1;
    long long magnitude = 0;
    long long limit = negative ? -(long long)INT_MIN : INT_MAX;
    while (*c >= '0' && *c <= '9') {
        magnitude = magnitude * 10 + (*c - '0');
        if (magnitude > limit) return -1;
        *c = read_byte(STDIN_FILENO);
    }
    *value = (int)(negative ? -magnitude : magnitude);
    return 0;
}
 
static int write_number(int fd, int value)
{
    char buf[32];
    size_t first = sizeof(buf);
    long long n = value;
    if (n < 0) n = -n;
    buf[--first] = '\n';
    do {
        buf[--first] = (char)('0' + n % 10);
        n /= 10;
    } while (n > 0);
    if (value < 0) buf[--first] = '-';
    return write_all(fd, buf + first, sizeof(buf) - first);
}

static int calculate(int file)
{
    for (;;) {
        if (write_all(STDOUT_FILENO, "+", 1) < 0)
            return error("Cannot send reply\n");
 
        int c = read_byte(STDIN_FILENO);
        int result = 0;
        int have_number = 0;
        while (c != '\n' && c != -1) {
            if (c == -2) return error("Cannot read command\n");
            if (space(c)) {
                c = read_byte(STDIN_FILENO);
                continue;
            }
 
            int number;
            if (read_number(&c, &number) < 0)
                return error("Invalid integer\n");
            if (c >= 0 && c != '\n' && !space(c))
                return error("Invalid separator\n");
 
            if (!have_number) {
                result = number;
                have_number = 1;
            } else {
                if (number == 0) return error("Division by zero\n");
                if (result == INT_MIN && number == -1)
                    return error("Integer overflow\n");
                result /= number;
            }
        }
 
        if (have_number && write_number(file, result) < 0)
            return error("Cannot write result\n");
        if (c == -1) return 0;
    }
}
 
int main(int argc, char **argv)
{
    if (argc != 2) return error("Expected output file name\n");
    int file = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (file < 0) return error("Cannot open output file\n");
    int status = calculate(file);
    if (close(file) < 0) return error("Cannot close output file\n");
    return status;
}
