#include <grp.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t pid = fork();

    if (pid == 0) {
        if (setgroups(0, NULL) != 0) {
            perror("setgroups");
            return 126;
        }
        if (setgid(65534) != 0) {
            perror("setgid");
            return 126;
        }
        if (setuid(65534) != 0) {
            perror("setuid");
            return 126;
        }

        if (setuid(0) == 0) {
            printf("child: FAIL, got root back\n");
            return 125;
        }
        printf("child: cannot get root back, good\n");

        execl("/usr/bin/id", "id", NULL);
        return 127;
    }

    int status;
    waitpid(pid, &status, 0);

    if (WIFEXITED(status))
        printf("parent: child exit code was %d\n", WEXITSTATUS(status));

    return 0;
}