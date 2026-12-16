#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <limits.h>
#include "io.h"

static int write_number(int fd, int value)
{
    char buf[32];
    int len = snprintf(buf, sizeof(buf), "%d\n", value);
    if (len < 0 || write_all(fd, buf, len) < 0)
        return error("Cannot write result\n");
    return 0;
}

static int calculate(int fd, Shared *sh, sem_t *ready, sem_t *done)
{
    int result = 0, have_number = 0;
    int sign = 1, digits = 0, has_sign = 0;
    long long value = 0;

    for (;;) {
        if (sem_post(done) < 0) return error("Cannot confirm data\n");
        if (wait_sem(ready)) return 1;
        if (sh->size == -2) return 1;

        int end = sh->size == 0;
        int count = end ? 1 : sh->size;
        for (int i = 0; i < count; ++i) {
            int c = end ? '\n' : (unsigned char)sh->data[i];
            if (isdigit(c)) {
                value = value * 10 + (c - '0');
                if (sign * value < INT_MIN || sign * value > INT_MAX)
                    return error("Invalid integer\n");
                digits = 1;
                continue;
            }
            if ((c == '+' || c == '-') && !digits && !has_sign) {
                sign = c == '-' ? -1 : 1;
                has_sign = 1;
                continue;
            }
            if (!isspace(c) || (has_sign && !digits))
                return error("Invalid integer\n");

            if (digits) {
                int number = (int)(sign * value);
                if (!have_number) {
                    result = number;
                    have_number = 1;
                } else {
                    if (number == 0) return error("Division by zero\n");
                    if (result == INT_MIN && number == -1)
                        return error("Integer overflow\n");
                    result /= number;
                }
                value = 0;
                sign = 1;
                digits = has_sign = 0;
            }
            if (c == '\n' && have_number) {
                if (write_number(fd, result)) return 1;
                have_number = 0;
            }
        }
        if (end) return 0;
    }
}

int child(const char *filename, Shared *sh, sem_t *ready, sem_t *done)
{
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    int failed;
    if (fd < 0) {
        failed = error("Cannot open output file\n");
    } else {
        failed = calculate(fd, sh, ready, done);
        if (close(fd) < 0) failed = error("Cannot close output file\n");
    }
    if (failed) {
        sh->size = -1;
        if (sem_post(done) < 0) return error("Cannot notify parent\n");
    }
    return failed;
}