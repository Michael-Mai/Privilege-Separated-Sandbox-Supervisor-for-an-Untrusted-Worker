#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "seccomp_policy.h"

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s policy worker\n", argv[0]);
        return 2;
    }

    pid_t pid = fork();

    if (pid == 0) {
        if (seccomp_apply(argv[1]) != 0) {
            perror("seccomp_apply");
            _exit(126);
        }
        execl(argv[2], argv[2], NULL);
        _exit(127);
    }

    int status;
    waitpid(pid, &status, 0);

    if (WIFSIGNALED(status))
        printf("parent: worker was killed by signal %d\n", WTERMSIG(status));
    else if (WIFEXITED(status))
        printf("parent: worker exit code was %d\n", WEXITSTATUS(status));

    return 0;
}