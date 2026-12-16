#ifndef LAB_IO_H
#define LAB_IO_H

#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    char data[512];
    int size;
} Shared;

int child(const char *filename, Shared *sh, sem_t *ready, sem_t *done);

static inline int write_all(int fd, const char *s, size_t len)
{
    while (len > 0) {
        ssize_t n = write(fd, s, len);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        s += n;
        len -= n;
    }
    return 0;
}

static inline int error(const char *message)
{
    write_all(STDERR_FILENO, message, strlen(message));
    return 1;
}

static inline int wait_sem(sem_t *sem)
{
    while (sem_wait(sem) < 0) {
        if (errno != EINTR) return error("Cannot wait for semaphore\n");
    }
    return 0;
}

#endif