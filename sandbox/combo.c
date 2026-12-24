#define _GNU_SOURCE
#include <grp.h>
#include <linux/close_range.h>
#include <seccomp.h>
#include <stdio.h>
#include <sys/prctl.h>
#include <sys/resource.h>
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

static void fail(const char *what)
{
    perror(what);
    _exit(126);
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s worker\n", argv[0]);
        return 2;
    }

    pid_t pid = fork();

    if (pid == 0) {
        if (setgroups(0, NULL) != 0)
            fail("setgroups");
        if (setgid(65534) != 0)
            fail("setgid");
        if (setuid(65534) != 0)
            fail("setuid");

        if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0)
            fail("prctl");

        struct rlimit rl = { .rlim_cur = 1, .rlim_max = 2 };

        if (setrlimit(RLIMIT_CPU, &rl) != 0)
            fail("setrlimit");

        if (close_range(3, ~0U, CLOSE_RANGE_CLOEXEC) != 0)
            fail("close_range");

        scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_KILL_PROCESS);

        if (ctx == NULL)
            _exit(126);

        for (size_t i = 0; i < sizeof allowed / sizeof allowed[0]; i++) {
            if (seccomp_rule_add(ctx, SCMP_ACT_ALLOW, allowed[i], 0) != 0)
                _exit(126);
        }

        if (seccomp_load(ctx) != 0)
            fail("seccomp_load");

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