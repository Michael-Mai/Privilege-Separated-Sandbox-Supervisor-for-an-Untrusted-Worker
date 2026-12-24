# Invariants

- A worker is never launched until the configured seccomp filter loads successfully; verified by setup-error audit records for missing or invalid policies.
- The worker cannot regain supplementary groups or the supervisor's user namespace capabilities; verified by identity setup and no-new-privileges checks.
- A timed worker is SIGKILLed within one 10 ms polling interval of its deadline; verified by timeout smoke test and audit classification.
- Denied syscalls terminate the worker with SIGSYS and map to `policy_denial`; verified by `unshare` and shell startup tests.
- Normal and denied workers leave no named sandbox cgroup behind; verified by `tests/assert_clean.sh`.
