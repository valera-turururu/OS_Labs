#ifndef LAB_IO_H
#define LAB_IO_H
 
#include <errno.h>
#include <unistd.h>
 
static int read_byte(int fd)
{
    unsigned char c;
    ssize_t n;
    do {
        n = read(fd, &c, 1);
    } while (n < 0 && errno == EINTR);
    if (n < 0) return -2;
    if (n == 0) return -1;
    return c;
}
 
static int write_all(int fd, const char *data, size_t size)
{
    while (size > 0) {
        ssize_t n = write(fd, data, size);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        data += n;
        size -= (size_t)n;
    }
    return 0;
}
 
static int error(const char *message)
{
    size_t n = 0;
    while (message[n] != '\0') ++n;
    write_all(STDERR_FILENO, message, n);
    return 1;
}
#endif
