#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t pid = fork();

    if (pid == 0) {
        printf("child: working for 2 seconds\n");
        sleep(2);
        printf("child: done\n");
        return 7;
    }

    printf("parent: waiting for child\n");

    int status;
    waitpid(pid, &status, 0);

    printf("parent: child finished\n");

    if (WIFEXITED(status))
        printf("parent: child exit code was %d\n", WEXITSTATUS(status));

    return 0;
}