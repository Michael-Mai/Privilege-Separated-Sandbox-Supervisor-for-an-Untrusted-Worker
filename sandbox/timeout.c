#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t pid = fork();

    if (pid == 0) {
        execl("/bin/sleep", "sleep", "10", NULL);
        return 127;
    }

    int status;
    int waited_ms = 0;
    int limit_ms = 2000;

    while (1) {
        pid_t got = waitpid(pid, &status, WNOHANG);

        if (got == pid) {
            printf("parent: child ended by itself\n");
            break;
        }

        if (waited_ms >= limit_ms) {
            printf("parent: too slow, killing child\n");
            kill(pid, SIGKILL);
            waitpid(pid, &status, 0);
            break;
        }

        usleep(100000);
        waited_ms += 100;
    }

    if (WIFSIGNALED(status))
        printf("parent: child was killed by signal %d\n", WTERMSIG(status));
    else if (WIFEXITED(status))
        printf("parent: child exit code was %d\n", WEXITSTATUS(status));

    return 0;
}