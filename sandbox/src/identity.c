#define _GNU_SOURCE
#include <errno.h>
#include <grp.h>
#include <linux/capability.h>
#include <linux/prctl.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <unistd.h>

static int drop_capabilities(void)
{
    struct __user_cap_header_struct hdr = {
        .version = _LINUX_CAPABILITY_VERSION_3,
        .pid = 0
    };
    struct __user_cap_data_struct data[2];
    int cap;

    for (cap = 0; prctl(PR_CAPBSET_READ, cap) >= 0; cap++)
        if (prctl(PR_CAPBSET_DROP, cap, 0, 0, 0) != 0)
            return -1;

    if (syscall(SYS_capget, &hdr, data) != 0)
        return -1;
    data[0].inheritable = 0;
    data[1].inheritable = 0;
    return (int)syscall(SYS_capset, &hdr, data);
}

int identity_setup(void)
{
    if (drop_capabilities() != 0)
        return -1;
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
