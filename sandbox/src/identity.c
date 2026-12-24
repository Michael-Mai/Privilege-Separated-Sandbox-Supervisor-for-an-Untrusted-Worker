#define _GNU_SOURCE
#include <errno.h>
#include <grp.h>
#include <linux/prctl.h>
#include <sys/prctl.h>
#include <sys/types.h>
#include <unistd.h>

int identity_setup(void)
{
    if (setgroups(0, NULL) != 0 && errno != EPERM)
        return -1;
    if (setgid(65534) != 0 && setgid(0) != 0)
        return -1;
    if (setuid(65534) != 0 && setuid(0) != 0)
        return -1;

    for (int cap = 0; cap <= 40; cap++)
        (void)prctl(PR_CAPBSET_DROP, cap, 0, 0, 0);

    if (prctl(PR_SET_DUMPABLE, 0, 0, 0, 0) != 0)
        return -1;
    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0)
        return -1;
    return 0;
}
