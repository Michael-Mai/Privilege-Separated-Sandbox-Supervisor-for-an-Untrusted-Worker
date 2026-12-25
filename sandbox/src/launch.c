#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/close_range.h>
#include <poll.h>
#include <sched.h>
#include <seccomp.h>
#include <signal.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "audit.h"
#include "identity.h"
#include "launch.h"
#include "rlimits.h"
#include "seccomp_policy.h"

enum {
    STAGE_NONE,
    STAGE_SECCOMP_PREPARE,
    STAGE_IDENTITY,
    STAGE_LIMITS,
    STAGE_FDS,
    STAGE_SECCOMP_LOAD,
    STAGE_EXEC,
    STAGE_SYNC
};

enum {
    SETUP_OK,
    SETUP_FAILED,
    SETUP_ABORT,
    SETUP_BROKEN
};

typedef struct {
    int stage;
    int err;
} setup_error;

static char *const clean_env[] = { "PATH=/usr/bin:/bin", NULL };
#ifndef SYS_pidfd_open
#define SYS_pidfd_open 434
#endif

static volatile sig_atomic_t stop_requested;

static void on_signal(int sig)
{
    (void)sig;
    stop_requested = 1;
}

static void install_handlers(void)
{
    struct sigaction sa = {0};

    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

static long ms_left(const struct timespec *deadline)
{
    struct timespec now;
    long ms;

    clock_gettime(CLOCK_MONOTONIC, &now);
    ms = (long)(deadline->tv_sec - now.tv_sec) * 1000 +
         (deadline->tv_nsec - now.tv_nsec) / 1000000;
    return ms < 0 ? 0 : ms;
}

static pid_t wait_blocking(pid_t pid, int *status)
{
    pid_t r;

    do {
        r = waitpid(pid, status, 0);
    } while (r < 0 && errno == EINTR);
    return r;
}

static __attribute__((noreturn)) void setup_fail(int fd, int stage, int err)
{
    setup_error e = { .stage = stage, .err = err };
    ssize_t w = write(fd, &e, sizeof e);

    (void)w;
    _exit(255);
}

static __attribute__((noreturn)) void child_run(const launch_config *cfg,
                                                int errfd)
{
    scmp_filter_ctx ctx;

    setpgid(0, 0);

    ctx = seccomp_prepare(cfg->policy_path);
    if (ctx == NULL)
        setup_fail(errfd, STAGE_SECCOMP_PREPARE, errno);
    if (identity_setup() != 0)
        setup_fail(errfd, STAGE_IDENTITY, errno);
    if (limits_setup() != 0)
        setup_fail(errfd, STAGE_LIMITS, errno);
    if (close_range(3, ~0U, CLOSE_RANGE_CLOEXEC) != 0)
        setup_fail(errfd, STAGE_FDS, errno);
    if (seccomp_enforce(ctx) != 0)
        setup_fail(errfd, STAGE_SECCOMP_LOAD, errno);

    execve(cfg->path, cfg->argv, clean_env);
    setup_fail(errfd, STAGE_EXEC, errno);
}

static int read_setup_status(int fd, const struct timespec *deadline,
                             setup_error *e)
{
    struct pollfd pfd = { .fd = fd, .events = POLLIN };
    size_t got = 0;

    while (got < sizeof *e) {
        int p = poll(&pfd, 1, (int)ms_left(deadline));
        ssize_t n;

        if (p < 0 && errno == EINTR) {
            if (stop_requested)
                return SETUP_ABORT;
            continue;
        }
        if (p == 0)
            return SETUP_ABORT;
        if (p < 0)
            return SETUP_BROKEN;

        n = read(fd, (char *)e + got, sizeof *e - got);
        if (n < 0 && errno == EINTR)
            continue;
        if (n < 0)
            return SETUP_BROKEN;
        if (n == 0)
            return got == 0 ? SETUP_OK : SETUP_BROKEN;
        got += (size_t)n;
    }
    return SETUP_FAILED;
}

static void reap_failed(launch_result *res, pid_t pid, int stage, int err)
{
    int status = 0;

    kill(-pid, SIGKILL);
    wait_blocking(pid, &status);
    res->setup_failed = 1;
    res->setup_stage = stage;
    res->setup_errno = err;
    res->status = status;
}

int launch_run(const launch_config *cfg, launch_result *res)
{
    int errp[2];
    struct timespec deadline;
    setup_error e = {0};
    pid_t pid;
    int status = 0;
    int rc;

    if (cfg == NULL || res == NULL)
        return -1;
    *res = (launch_result){0};

    if (pipe2(errp, O_CLOEXEC) != 0)
        return -1;

    stop_requested = 0;
    install_handlers();
    clock_gettime(CLOCK_MONOTONIC, &deadline);
    deadline.tv_sec += cfg->timeout_sec;

    pid = (pid_t)syscall(SYS_clone, CLONE_NEWPID | SIGCHLD, 0, 0, 0, 0);
    if (pid < 0) {
        close(errp[0]);
        close(errp[1]);
        return -1;
    }

    if (pid == 0) {
        close(errp[0]);
        child_run(cfg, errp[1]);
    }

    close(errp[1]);
    res->pid = pid;
    setpgid(pid, pid);

    rc = read_setup_status(errp[0], &deadline, &e);
    close(errp[0]);

    if (rc == SETUP_FAILED) {
        reap_failed(res, pid, e.stage, e.err);
        return 0;
    }
    if (rc == SETUP_BROKEN) {
        reap_failed(res, pid, STAGE_SYNC, EIO);
        return 0;
    }
    if (rc == SETUP_ABORT) {
        res->interrupted = stop_requested ? 1 : 0;
        res->timed_out = !res->interrupted;
        kill(-pid, SIGKILL);
        wait_blocking(pid, &status);
        res->status = status;
        return 0;
    }

    int pidfd = (int)syscall(SYS_pidfd_open, pid, 0);

    for (;;) {
        pid_t got = waitpid(pid, &status, WNOHANG);

        if (got == pid)
            break;
        if (got < 0 && errno != EINTR) {
            kill(-pid, SIGKILL);
            if (pidfd >= 0)
                close(pidfd);
            return -1;
        }
        if (stop_requested) {
            res->interrupted = 1;
            kill(-pid, SIGKILL);
            wait_blocking(pid, &status);
            break;
        }
        if (ms_left(&deadline) == 0) {
            res->timed_out = 1;
            kill(-pid, SIGKILL);
            wait_blocking(pid, &status);
            break;
        }
        if (pidfd >= 0) {
            struct pollfd pf = { .fd = pidfd, .events = POLLIN };
            long wait_ms = ms_left(&deadline);

            if (wait_ms > 50)
                wait_ms = 50;
            poll(&pf, 1, (int)wait_ms);
        } else {
            nanosleep(&(struct timespec){ .tv_nsec = 10000000 }, NULL);
        }
    }

    if (pidfd >= 0)
        close(pidfd);
    kill(-pid, SIGKILL);
    res->status = status;
    return 0;
}