#include <stdio.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t pid = fork();

    if (pid == 0) {
        struct rlimit rl = { .rlim_cur = 1, .rlim_max = 2 };

        if (setrlimit(RLIMIT_CPU, &rl) != 0) {
            perror("setrlimit");
            return 126;
        }

        execl("/bin/sh", "sh", "-c", "while :; do :; done", NULL);
        return 127;
    }

    int status;
    waitpid(pid, &status, 0);

    if (WIFSIGNALED(status))
        printf("parent: child was killed by signal %d\n", WTERMSIG(status));
    else if (WIFEXITED(status))
        printf("parent: child exit code was %d\n", WEXITSTATUS(status));

    return 0;
}