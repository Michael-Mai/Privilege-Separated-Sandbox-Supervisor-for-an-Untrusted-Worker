#ifndef CLASSIFY_H
#define CLASSIFY_H

#include "launch.h"

typedef enum {
    OUTCOME_OK,
    OUTCOME_APP_FAILURE,
    OUTCOME_POLICY_DENIAL,
    OUTCOME_LIMIT,
    OUTCOME_TIMEOUT,
    OUTCOME_INTERRUPTED,
    OUTCOME_SETUP_ERROR
} outcome_t;

outcome_t classify_result(const launch_result *res);
const char *outcome_name(outcome_t o);

#endif