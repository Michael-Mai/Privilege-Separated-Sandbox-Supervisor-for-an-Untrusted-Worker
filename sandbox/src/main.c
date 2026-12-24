#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "audit.h"
#include "classify.h"
#include "launch.h"

#define EXIT_WORKER_OK 0
#define EXIT_USAGE 2
#define EXIT_SUPERVISOR_ERROR 3
#define EXIT_WORKER_CONTAINED 4
#define EXIT_WORKER_FAILED 5
#define EXIT_INTERRUPTED 130

#define DEFAULT_TIMEOUT_SEC 10
#define DEFAULT_AUDIT_PATH "results/sandboxed/audit.jsonl"
#define DEFAULT_POLICY_PATH "policy/worker.policy"

static void usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s [-p policy] [-t seconds] [-a auditlog] -- worker [args...]\n",
            prog);
}

static int parse_timeout(const char *s, unsigned *out)
{
    char *end = NULL;
    unsigned long v;

    errno = 0;
    v = strtoul(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0' || v == 0 || v > UINT_MAX)
        return -1;
    *out = (unsigned)v;
    return 0;
}

static int exit_code_for(outcome_t o)
{
    switch (o) {
    case OUTCOME_OK:
        return EXIT_WORKER_OK;
    case OUTCOME_APP_FAILURE:
        return EXIT_WORKER_FAILED;
    case OUTCOME_POLICY_DENIAL:
    case OUTCOME_LIMIT:
    case OUTCOME_TIMEOUT:
        return EXIT_WORKER_CONTAINED;
    case OUTCOME_INTERRUPTED:
        return EXIT_INTERRUPTED;
    default:
        return EXIT_SUPERVISOR_ERROR;
    }
}

int main(int argc, char **argv)
{
    const char *policy_path = DEFAULT_POLICY_PATH;
    const char *audit_path = DEFAULT_AUDIT_PATH;
    unsigned timeout_sec = DEFAULT_TIMEOUT_SEC;
    launch_config cfg = {0};
    launch_result res = {0};
    outcome_t outcome;
    int opt;

    while ((opt = getopt(argc, argv, "+p:t:a:h")) != -1) {
        switch (opt) {
        case 'p':
            policy_path = optarg;
            break;
        case 't':
            if (parse_timeout(optarg, &timeout_sec) != 0) {
                fprintf(stderr, "invalid timeout: %s\n", optarg);
                return EXIT_USAGE;
            }
            break;
        case 'a':
            audit_path = optarg;
            break;
        default:
            usage(argv[0]);
            return EXIT_USAGE;
        }
    }

    if (optind >= argc) {
        usage(argv[0]);
        return EXIT_USAGE;
    }

    if (audit_open(audit_path) != 0) {
        perror("audit_open");
        return EXIT_SUPERVISOR_ERROR;
    }

    cfg.path = argv[optind];
    cfg.argv = &argv[optind];
    cfg.policy_path = policy_path;
    cfg.timeout_sec = timeout_sec;

    audit_event("supervisor_start", "worker=%s timeout=%u policy=%s",
                cfg.path, cfg.timeout_sec, cfg.policy_path);

    if (launch_run(&cfg, &res) != 0) {
        audit_event("supervisor_error", "stage=launch");
        audit_close();
        return EXIT_SUPERVISOR_ERROR;
    }

    outcome = classify_result(&res);

    audit_event("worker_outcome",
                "pid=%d status=%d outcome=%s timed_out=%d interrupted=%d setup_stage=%d setup_errno=%d",
                (int)res.pid, res.status, outcome_name(outcome),
                res.timed_out, res.interrupted,
                res.setup_stage, res.setup_errno);

    audit_close();
    return exit_code_for(outcome);
}