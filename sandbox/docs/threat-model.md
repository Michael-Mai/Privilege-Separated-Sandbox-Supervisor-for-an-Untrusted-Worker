# Threat Model

## Trust boundary

- The supervisor is trusted. It runs as root and holds the policy, the audit log and the right to kill.
- The worker is untrusted. It may be hostile or buggy. It starts with no authority and receives only what the policy allows.

## What the worker is given

- Unprivileged identity: uid and gid 65534, no supplementary groups.
- `NO_NEW_PRIVS`, so exec cannot gain privileges.
- Only fds 0, 1 and 2. All others are closed on exec.
- A clean environment containing only PATH.
- Its own process group, so the supervisor can kill every descendant.
- Limits: 1 s CPU (soft), 256 MB address space, 1 MB file size, 32 processes, no core dumps.
- A syscall allowlist. Everything not listed kills the process with SIGSYS.

## Attacker capabilities assumed

- Arbitrary code execution inside the worker.
- Any syscall, any arguments, any timing.
- It can fork, spin, allocate memory and write files, subject to the limits above.

## Attacks considered

| Attack | Mechanism | Evidence |
|---|---|---|
| Infinite loop | RLIMIT_CPU, then timeout | test `loop` |
| Fork bomb | RLIMIT_NPROC | test `forkbomb` |
| Memory exhaustion | RLIMIT_AS | test `memhog` |
| Read /etc/passwd | `openat` not allowed | test `readsecret` |
| Write a file | `openat` not allowed | test `writefile` |
| Open a network socket | `socket` not allowed | test `net` |
| ptrace | `ptrace` not allowed | test `ptrace` |
| Survive the timeout via a child | process-group kill | test `orphan` |
| Inherit an open fd | O_CLOEXEC and close_range | test `fds` |
| Run as root | identity drop, fail closed | test `uid` |
| Read supervisor environment | clean envp | test `env` |
| Supervisor interrupted | signal handler kills the group | manual Ctrl-C test |

## Failure behavior

Setup fails closed. If the identity drop, limits, policy parse or filter load fails, the worker never runs. The supervisor logs the failed stage and errno and exits with code 3. A malformed policy file is also an error, never a weaker filter.

## Out of scope

See limitations.md.