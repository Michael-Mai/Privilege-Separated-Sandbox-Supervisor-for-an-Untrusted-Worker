#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t pid = fork();

    if (pid == 0) {
        printf("child: about to become echo\n");
        execl("/bin/echo", "echo", "hello from the new program", NULL);
        printf("child: exec failed\n");
        return 127;
    }

    int status;
    waitpid(pid, &status, 0);

    if (WIFEXITED(status))
        printf("parent: child exit code was %d\n", WEXITSTATUS(status));

    return 0;
}