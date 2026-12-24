#include <ctype.h>
#include <errno.h>
#include <seccomp.h>
#include <stdio.h>
#include <string.h>
#include <sys/prctl.h>

#include "seccomp_policy.h"

#define LINE_MAX_LEN 128

static char *trim(char *s)
{
    char *end;

    while (isspace((unsigned char)*s))
        s++;
    end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1]))
        end--;
    *end = '\0';
    return s;
}

static int add_from_file(scmp_filter_ctx ctx, FILE *fp)
{
    char line[LINE_MAX_LEN];

    while (fgets(line, sizeof line, fp) != NULL) {
        char *hash;
        char *name;
        int nr;

        if (strchr(line, '\n') == NULL && !feof(fp)) {
            errno = EINVAL;
            return -1;
        }

        hash = strchr(line, '#');
        if (hash != NULL)
            *hash = '\0';

        name = trim(line);
        if (*name == '\0')
            continue;

        nr = seccomp_syscall_resolve_name(name);
        if (nr == __NR_SCMP_ERROR) {
            errno = EINVAL;
            return -1;
        }
        if (seccomp_rule_add(ctx, SCMP_ACT_ALLOW, nr, 0) != 0) {
            errno = EINVAL;
            return -1;
        }
    }

    if (ferror(fp)) {
        errno = EIO;
        return -1;
    }
    return 0;
}

scmp_filter_ctx seccomp_prepare(const char *policy_path)
{
    scmp_filter_ctx ctx;
    FILE *fp;
    int err;

    if (policy_path == NULL) {
        errno = EINVAL;
        return NULL;
    }

    fp = fopen(policy_path, "r");
    if (fp == NULL)
        return NULL;

    ctx = seccomp_init(SCMP_ACT_KILL_PROCESS);
    if (ctx == NULL) {
        fclose(fp);
        errno = ENOMEM;
        return NULL;
    }

    if (add_from_file(ctx, fp) != 0) {
        err = errno;
        fclose(fp);
        seccomp_release(ctx);
        errno = err;
        return NULL;
    }

    fclose(fp);
    return ctx;
}

int seccomp_enforce(scmp_filter_ctx ctx)
{
    int rc;
    int err;

    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0) {
        err = errno;
        seccomp_release(ctx);
        errno = err;
        return -1;
    }

    rc = seccomp_load(ctx);
    seccomp_release(ctx);

    if (rc < 0) {
        errno = -rc;
        return -1;
    }
    return 0;
}

int seccomp_apply(const char *policy_path)
{
    scmp_filter_ctx ctx = seccomp_prepare(policy_path);

    if (ctx == NULL)
        return -1;
    return seccomp_enforce(ctx);
}