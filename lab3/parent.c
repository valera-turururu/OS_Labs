#define _POSIX_C_SOURCE 200809L
#include <limits.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include "io.h"

static Shared *create_memory(void)
{
    char name[32];
    snprintf(name, sizeof(name), "/lab3_mem_%ld", (long)getpid());
    int fd = shm_open(name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd < 0) return MAP_FAILED;

    Shared *sh = MAP_FAILED;
    if (shm_unlink(name) == 0 && ftruncate(fd, sizeof(Shared)) == 0)
        sh = mmap(NULL, sizeof(Shared), PROT_READ | PROT_WRITE,
                  MAP_SHARED, fd, 0);
    close(fd);
    return sh;
}

static sem_t *create_sem(const char *label)
{
  char name[32];
    snprintf(name, sizeof(name), "/lab3_%s_%ld", label, (long)getpid());
    sem_t *sem = sem_open(name, O_CREAT | O_EXCL, 0600, 0);
    if (sem != SEM_FAILED && sem_unlink(name) < 0) {
        sem_close(sem);
        return SEM_FAILED;
    }
    return sem;
}

static int read_byte(void)
{
    unsigned char c;
    ssize_t n;
    do {
        n = read(STDIN_FILENO, &c, 1);
    } while (n < 0 && errno == EINTR);
    if (n < 0) return -2;
    return n == 0 ? -1 : c;
}

static int send_commands(Shared *sh, sem_t *ready, sem_t *done)
{
    int c = 0;
    for (;;) {
        if (wait_sem(done)) return 1;
        if (sh->size == -1) return 1;

        sh->size = 0;
        while (c >= 0 && sh->size < (int)sizeof(sh->data)) {
            c = read_byte();
            if (c < 0) break;
            sh->data[sh->size++] = (char)c;
            if (c == '\n') break;
        }
        if (c == -2) sh->size = -2;
        int end = sh->size == 0;
        if (sem_post(ready) < 0) return error("Cannot send data\n");
        if (c == -2) return error("Cannot read input\n");
        if (end) return 0;
    }
}

int main(void)
{
    char filename[PATH_MAX];
    size_t len = 0;
    int c;
    while ((c = read_byte()) >= 0 && c != '\n') {
        if (c == 0 || len + 1 == sizeof(filename))
            return error("Invalid output file name\n");
        filename[len++] = (char)c;
    }
    if (c == -2) return error("Cannot read input\n");
    if (len && filename[len - 1] == '\r') --len;
    if (!len) return error("Invalid output file name\n");
    filename[len] = '\0';

    Shared *sh = create_memory();
    if (sh == MAP_FAILED) return error("Cannot create shared memory\n");
    sem_t *ready = create_sem("ready");
    sem_t *done = create_sem("done");
    if (ready == SEM_FAILED || done == SEM_FAILED)
        return error("Cannot create semaphore\n");

    pid_t pid = fork();
    if (pid < 0) return error("Cannot fork\n");
    int failed;
    if (pid == 0) {
        failed = child(filename, sh, ready, done);
    } else {
        failed = send_commands(sh, ready, done);
        int status;
        while (waitpid(pid, &status, 0) < 0) {
            if (errno != EINTR) return error("Cannot wait for child\n");
        }
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) failed = 1;
    }

    if (sem_close(ready) < 0) failed = error("Cannot close ready\n");
    if (sem_close(done) < 0) failed = error("Cannot close done\n");
    if (munmap(sh, sizeof(Shared)) < 0) failed = error("Cannot unmap\n");
    return failed;
}