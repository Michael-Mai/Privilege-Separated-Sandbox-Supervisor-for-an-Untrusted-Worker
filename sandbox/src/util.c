#define _GNU_SOURCE
#include <errno.h>
#include <time.h>

int monotonic_seconds(unsigned long *out)
{
    struct timespec ts;

    if (out == NULL)
        return -1;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return -1;
    *out = (unsigned long)ts.tv_sec;
    return 0;
}

int errno_or_one(void)
{
    return errno != 0 ? errno : 1;
}
