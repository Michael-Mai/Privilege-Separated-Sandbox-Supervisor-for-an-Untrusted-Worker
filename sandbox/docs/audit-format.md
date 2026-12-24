# Audit Format

## Event Schema

Each audit record is one JSON object on one line:

- `ts`: UTC ISO-8601 timestamp.
- `event`: `supervisor_start`, `worker_outcome`, or `supervisor_error`.
- `detail`: escaped textual detail string.

## Classification Rules

- Exit 0: `ok`.
- Nonzero exit: `app_failure`.
- SIGSYS: `policy_denial`.
- SIGKILL/SIGXCPU/SIGXFSZ: `limit` unless the deadline fired, in which case `timeout`.
- Setup failure or no wait status: `setup_error`.
