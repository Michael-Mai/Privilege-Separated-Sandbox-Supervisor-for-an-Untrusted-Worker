# Technical Report

## Summary

This project provides a privilege-separated Linux worker supervisor with process, namespace, resource, and syscall containment.

## Design and Implementation

The supervisor parses CLI options, opens a JSONL audit log, forks a worker, performs ordered namespace/identity/resource/seccomp setup, waits with a monotonic deadline, and classifies exit signals. Cgroup v2 setup is attempted but explicitly best-effort.

## Evaluation

Run `scripts/run_suite.sh` for true, application failure, timeout, policy denial, and missing executable cases. Run `tests/assert_clean.sh` afterward to verify cleanup.

## Limitations

See `limitations.md`. Kernel namespace support and cgroup delegation are environment-dependent.
