#include <sys/resource.h>

#include "rlimits.h"

#define CPU_SOFT_SEC 1
#define CPU_HARD_SEC 2
#define MEMORY_BYTES (256UL * 1024 * 1024)
#define FILE_BYTES (1UL * 1024 * 1024)
#define MAX_PROCS 32

static int set_limit(int resource, rlim_t soft, rlim_t hard)
{
    struct rlimit rl = { .rlim_cur = soft, .rlim_max = hard };

    return setrlimit(resource, &rl);
}

int limits_setup(void)
{
    if (set_limit(RLIMIT_CPU, CPU_SOFT_SEC, CPU_HARD_SEC) != 0)
        return -1;
    if (set_limit(RLIMIT_AS, MEMORY_BYTES, MEMORY_BYTES) != 0)
        return -1;
    if (set_limit(RLIMIT_FSIZE, FILE_BYTES, FILE_BYTES) != 0)
        return -1;
    if (set_limit(RLIMIT_NPROC, MAX_PROCS, MAX_PROCS) != 0)
        return -1;
    if (set_limit(RLIMIT_CORE, 0, 0) != 0)
        return -1;

    return 0;
}