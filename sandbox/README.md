# Privilege-Separated Sandbox Supervisor

A supervisor that runs an untrusted worker with dropped privileges, resource limits and a syscall allowlist, then logs what happened.

## Requirements

- Linux with seccomp support (kernel 5.11+ and glibc 2.34+, for close_range)
- gcc, make, libseccomp (Arch: `sudo pacman -S libseccomp`; Debian/Ubuntu: `sudo apt install libseccomp-dev`)
- strace, only to generate new policy files
- root, to drop the worker to the `nobody` user

## Build

    make

## Run

    sudo ./sandbox [-t seconds] [-p policy] [-a auditlog] -- worker [args]

The worker must be statically linked and readable by `nobody` (for example, under /tmp).

Exit codes:

| Code | Meaning |
|---|---|
| 0 | worker finished normally |
| 3 | supervisor or setup failed, worker did not run |
| 4 | worker contained (syscall denied, limit hit, or timeout) |
| 5 | worker failed on its own |
| 130 | interrupted with Ctrl-C |

## Test

    sudo ./scripts/run_suite.sh

Runs 15 workers: a benign control, an ordinary-failure control, 9 attack or limit workers, and 4 that check what the worker inherits. Passes only if the exit code is as expected, the worker never prints ESCAPED, and no process is left behind.

    sudo ./scripts/demo.sh

Builds, runs the suite and prints the audit log entries from that run.

On a fresh machine: `sudo ./scripts/setup.sh` installs dependencies, builds and runs the suite.

`sudo ./scripts/collect_baselines.sh` saves the unsandboxed baselines to results/baseline/.

## Policy files

`policy/*.policy` list one allowed syscall name per line. `#` starts a comment. Everything not listed kills the worker. A misspelled name stops the run.

To make a policy for a new worker:

    strace -f -qq -o /tmp/trace.txt ./worker
    awk '{print $2}' /tmp/trace.txt | cut -d'(' -f1 | grep -E '^[a-z_0-9]+$' | sort -u > policy/new.policy

To generate a policy for a worker in one step: `./scripts/make_policies.sh ./worker policy/new.policy`

## Layout

- `src/` supervisor source
- `policy/` syscall allowlists
- `workers/mine/` test workers, one attack each
- `scripts/` test suite and demo
- `docs/` threat model and limitations
- `results/sandboxed/audit.jsonl` audit log, one JSON line per event

## Documentation

- docs/threat-model.md
- docs/limitations.md