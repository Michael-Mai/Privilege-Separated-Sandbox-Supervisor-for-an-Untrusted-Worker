#ifndef LAUNCH_H
#define LAUNCH_H

#include <sys/types.h>

typedef struct {
    const char *path;
    char *const *argv;
    const char *policy_path;
    unsigned timeout_sec;
} launch_config;

typedef struct {
    pid_t pid;
    int status;
    int timed_out;
    int interrupted;
    int setup_failed;
    int setup_stage;
    int setup_errno;
} launch_result;

int launch_run(const launch_config *cfg, launch_result *res);

#endif