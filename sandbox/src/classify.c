#include <signal.h>
#include <sys/wait.h>

#include "classify.h"

outcome_t classify_result(const launch_result *res)
{
    if (res->setup_failed)
        return OUTCOME_SETUP_ERROR;

    if (res->interrupted)
        return OUTCOME_INTERRUPTED;

    if (res->timed_out)
        return OUTCOME_TIMEOUT;

    if (WIFEXITED(res->status)) {
        if (WEXITSTATUS(res->status) == 0)
            return OUTCOME_OK;
        return OUTCOME_APP_FAILURE;
    }

    if (WIFSIGNALED(res->status)) {
        switch (WTERMSIG(res->status)) {
        case SIGSYS:
            return OUTCOME_POLICY_DENIAL;
        case SIGXCPU:
        case SIGXFSZ:
        case SIGKILL:
            return OUTCOME_LIMIT;
        default:
            return OUTCOME_APP_FAILURE;
        }
    }

    return OUTCOME_SETUP_ERROR;
}

const char *outcome_name(outcome_t o)
{
    switch (o) {
    case OUTCOME_OK:
        return "ok";
    case OUTCOME_APP_FAILURE:
        return "app_failure";
    case OUTCOME_POLICY_DENIAL:
        return "policy_denial";
    case OUTCOME_LIMIT:
        return "limit";
    case OUTCOME_TIMEOUT:
        return "timeout";
    case OUTCOME_INTERRUPTED:
        return "interrupted";
    case OUTCOME_SETUP_ERROR:
        return "setup_error";
    }
    return "unknown";
}