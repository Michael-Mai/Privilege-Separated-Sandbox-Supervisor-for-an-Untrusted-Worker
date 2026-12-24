#ifndef SECCOMP_POLICY_H
#define SECCOMP_POLICY_H

#include <seccomp.h>

scmp_filter_ctx seccomp_prepare(const char *policy_path);
int seccomp_enforce(scmp_filter_ctx ctx);
int seccomp_apply(const char *policy_path);

#endif