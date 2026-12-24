# Limitations

What this sandbox does not stop, and where its results can mislead.

## Filesystem

- The worker sees the real host filesystem. There is no pivot_root or chroot.
- File access is blocked only because open/openat are not on the syscall allowlist. A worker whose policy allows openat can read anything the `nobody` user can read.
- Seccomp cannot inspect path arguments (they are pointers), so it cannot allow "only /tmp/x".

## Isolation not implemented

- No PID, mount, network or user namespaces. Network access is blocked only by the missing `socket` syscall.
- No cgroups. Resource control relies on rlimits.
- A descendant that calls `setsid` leaves the process group and survives the group kill. This is blocked only while `setsid` is off the allowlist.

## Resource limits

- RLIMIT_NPROC counts all processes of uid 65534 on the host, not just this worker's.
- RLIMIT_AS limits virtual address space, not resident memory.
- Memory and process limits make `malloc` and `fork` fail. A worker that handles the failure exits with code 0, and the log records `outcome=ok` even though a limit stopped it.

## Classification

- `SIGKILL` is mapped to `limit`. It can also come from the kernel OOM killer or from the worker killing itself, and the log cannot tell these apart.
- In the attack tests, seccomp killed each worker before any rlimit applied, so those results say nothing about the rlimits. The limits were tested separately, under looser policies (`memhog.policy`, `forkbomb.policy`).

## Policy

- Each policy was generated from a `strace` of a benign run. A code path the trace did not exercise can need a syscall that is missing, and the worker is then killed with SIGSYS. This fails safe, but it can look like an attack.
- Policies allow syscalls by name only. There is no argument filtering.
- Workers must be statically linked. A dynamic binary needs `openat` and `mmap` to load libraries.

## Privileges

- The supervisor must run as root to drop the worker to `nobody`. Without root, setup fails and no worker runs.
- The audit log is written by the supervisor, so a root-run log is owned by root.