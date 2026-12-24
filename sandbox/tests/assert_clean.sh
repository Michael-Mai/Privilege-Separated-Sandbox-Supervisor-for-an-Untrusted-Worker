#!/bin/sh
set -e

leaks=$(find /sys/fs/cgroup -maxdepth 1 -type d -name 'sandbox-*' 2>/dev/null | wc -l)
if [ "$leaks" -ne 0 ]; then
    echo "FAIL: $leaks sandbox cgroup(s) remain" >&2
    exit 1
fi

if pgrep -f '/bin/sleep 5' >/dev/null 2>&1; then
    echo 'FAIL: timeout worker remains' >&2
    exit 1
fi

echo 'PASS: no sandbox cgroup or timeout-worker leak'
