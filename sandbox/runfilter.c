#include <seccomp.h>
#include <stdio.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

static const int allowed[] = {
    SCMP_SYS(arch_prctl),
    SCMP_SYS(brk),
    SCMP_SYS(execve),
    SCMP_SYS(exit_group),
    SCMP_SYS(fstat),
    SCMP_SYS(getrandom),
    SCMP_SYS(mprotect),
    SCMP_SYS(prlimit64),
    SCMP_SYS(readlinkat),
    SCMP_SYS(rseq),
    SCMP_SYS(set_robust_list),
    SCMP_SYS(set_tid_address),
    SCMP_SYS(write)
};

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s worker\n", argv[0]);
        return 2;
    }

    pid_t pid = fork();

    if (pid == 0) {
        if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) {
            perror("prctl");
            _exit(126);
        }

        scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_KILL_PROCESS);

        if (ctx == NULL)
            _exit(126);

        for (size_t i = 0; i < sizeof allowed / sizeof allowed[0]; i++) {
            if (seccomp_rule_add(ctx, SCMP_ACT_ALLOW, allowed[i], 0) != 0)
                _exit(126);
        }

        if (seccomp_load(ctx) != 0)
            _exit(126);

        seccomp_release(ctx);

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