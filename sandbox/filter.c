#include <seccomp.h>
#include <stdio.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t pid = fork();

    if (pid == 0) {
        if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) {
            perror("prctl");
            return 126;
        }

        scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_ALLOW);

        if (ctx == NULL)
            return 126;

        if (seccomp_rule_add(ctx, SCMP_ACT_KILL_PROCESS, SCMP_SYS(socket), 0) != 0) {
            perror("seccomp_rule_add");
            return 126;
        }

        if (seccomp_load(ctx) != 0) {
            perror("seccomp_load");
            return 126;
        }

        seccomp_release(ctx);

        printf("child: filter loaded, trying socket()\n");
        fflush(stdout);

        int s = socket(AF_INET, SOCK_STREAM, 0);

        printf("child: socket worked, fd %d\n", s);
        return 0;
    }

    int status;
    waitpid(pid, &status, 0);

    if (WIFSIGNALED(status))
        printf("parent: child was killed by signal %d\n", WTERMSIG(status));
    else if (WIFEXITED(status))
        printf("parent: child exit code was %d\n", WEXITSTATUS(status));

    return 0;
}   