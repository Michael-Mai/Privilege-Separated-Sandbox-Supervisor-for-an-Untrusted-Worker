#!/bin/bash
cd "$1" || exit 1
old=$(cat /proc/sys/kernel/core_pattern)
restore() { printf '%s' "$old" > /proc/sys/kernel/core_pattern; }
trap restore EXIT

echo "== net killed by seccomp, core_pattern = helper pipe"
time (for i in $(seq 1 30); do ./sandbox -t 10 -p policy/worker.policy -a /tmp/gap_audit.jsonl -- /tmp/sbx/net > /dev/null; done)

echo core > /proc/sys/kernel/core_pattern

echo "== net killed by seccomp, core_pattern = plain file"
time (for i in $(seq 1 30); do ./sandbox -t 10 -p policy/worker.policy -a /tmp/gap_audit.jsonl -- /tmp/sbx/net > /dev/null; done)
