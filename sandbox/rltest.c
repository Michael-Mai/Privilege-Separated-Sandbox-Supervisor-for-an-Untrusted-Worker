#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "rlimits.h"

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s worker\n", argv[0]);
        return 2;
    }

    pid_t pid = fork();

    if (pid == 0) {
        if (limits_setup() != 0) {
            perror("limits_setup");
            _exit(126);
        }
        execl(argv[1], argv[1], NULL);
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