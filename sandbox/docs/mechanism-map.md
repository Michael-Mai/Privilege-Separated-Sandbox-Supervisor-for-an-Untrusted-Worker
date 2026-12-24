# Mechanism Map

| Threat | Mitigation | Evidence |
|---|---|---|
| Syscall abuse | libseccomp default-deny allowlist | SIGSYS audit outcome |
| Privilege or group abuse | user namespace, setgroups deny, uid/gid reduction, capability bounding | setup and identity tests |
| Fork or process exhaustion | RLIMIT_NPROC and cgroup pids.max | limit audits |
| Memory or CPU abuse | RLIMIT_AS/CPU and cgroup limits | limit audits |
| Infinite execution | monotonic-deadline SIGKILL | timeout audit outcome |
| Host filesystem/network side effects | private mount and network namespaces plus `/tmp` tmpfs | namespace setup; network denial |
| Supervisor crash leaving state | cgroup and process cleanup | assert-clean test |
