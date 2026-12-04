#define _POSIX_C_SOURCE 200809L
#include <limits.h>
#include <signal.h>
#include <sys/wait.h>
#include "io.h"
 
int main(void)
{
    char filename[PATH_MAX];
    size_t length = 0;
    int c;
    while ((c = read_byte(STDIN_FILENO)) >= 0 && c != '\n') {
        if (c == 0 || length + 1 == sizeof(filename))
            return error("Invalid output file name\n");
        filename[length++] = (char)c;
    }
    if (c == -2) return error("Cannot read input\n");
    if (length > 0 && filename[length - 1] == '\r') --length;
    if (length == 0) return error("Invalid output file name\n");
    filename[length] = '\0';
 
    struct sigaction action = {0};
    action.sa_handler = SIG_IGN;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGPIPE, &action, NULL) < 0)
        return error("Cannot configure SIGPIPE\n");
 
    int commands[2], replies[2];
    if (pipe(commands) < 0 || pipe(replies) < 0)
        return error("Cannot create pipe\n");
 
    pid_t pid = fork();
    if (pid < 0) return error("Cannot fork\n");
    if (pid == 0) {
        close(commands[1]);
        close(replies[0]);
        if (dup2(commands[0], STDIN_FILENO) < 0 ||
            dup2(replies[1], STDOUT_FILENO) < 0)
            _exit(error("Cannot redirect streams\n"));
        close(commands[0]);
        close(replies[1]);
 
        char *args[] = {"./child", filename, NULL};
        char *env[] = {0};
        execve(args[0], args, env);
        _exit(error("Cannot run ./child\n"));
    }

    close(commands[0]);
    close(replies[1]);
 
    char buffer[512];
    int failed = 0;
    while (!failed) {
        int reply = read_byte(replies[0]);
        if (reply == -1) break;
        if (reply != '+') {
            failed = error("Cannot read reply\n");
            break;
        }
 
        c = read_byte(STDIN_FILENO);
        if (c == -1) break;
 
        size_t used = 0;
        for (;;) {
            if (c == -2) {
                failed = error("Cannot read input\n");
                break;
            }
            if (c == -1) c = '\n';
            buffer[used++] = (char)c;
            if (used == sizeof(buffer) || c == '\n') {
                if (write_all(commands[1], buffer, used) < 0) {
                    failed = error("Cannot send command\n");
                    break;
                }
                used = 0;
            }
            if (c == '\n') break;
            c = read_byte(STDIN_FILENO);
        }
    }
 
    close(commands[1]);
    close(replies[0]);
 
    int status;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) return error("Cannot wait for child\n");
    }
    if (!WIFEXITED(status)) return error("Child interrupted\n");
    if (failed) return 1;
    return WEXITSTATUS(status);
}

