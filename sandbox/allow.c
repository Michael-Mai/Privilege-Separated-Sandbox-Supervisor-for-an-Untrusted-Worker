#include <seccomp.h>
#include <stdio.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t pid = fork();

    if (pid == 0) {
        static const char m1[] = "child: write is allowed\n";
        static const char m2[] = "child: getpid worked\n";

        if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) {
            perror("prctl");
            return 126;
        }

        scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_KILL_PROCESS);

        if (ctx == NULL)
            return 126;

        if (seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(write), 0) != 0)
            return 126;
        if (seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(exit_group), 0) != 0)
            return 126;

        if (seccomp_load(ctx) != 0) {
            perror("seccomp_load");
            return 126;
        }

        seccomp_release(ctx);

        write(1, m1, sizeof m1 - 1);
        syscall(SYS_getpid);
        write(1, m2, sizeof m2 - 1);
        _exit(0);
    }

    int status;
    waitpid(pid, &status, 0);

    if (WIFSIGNALED(status))
        printf("parent: child was killed by signal %d\n", WTERMSIG(status));
    else if (WIFEXITED(status))
        printf("parent: child exit code was %d\n", WEXITSTATUS(status));

    return 0;
}