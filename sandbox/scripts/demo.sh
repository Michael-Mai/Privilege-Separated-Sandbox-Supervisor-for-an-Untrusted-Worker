#!/bin/bash
cd "$(dirname "$0")/.." || exit 1

if [ "$(id -u)" -ne 0 ]; then
    echo "run with sudo: sudo ./scripts/demo.sh"
    exit 1
fi

make || exit 1
mkdir -p results/sandboxed

before=$(wc -l < results/sandboxed/audit.jsonl 2>/dev/null || echo 0)

echo
echo "=== running the test suite ==="
./scripts/run_suite.sh
status=$?

echo
echo "=== what the audit log recorded ==="
tail -n +$((before + 1)) results/sandboxed/audit.jsonl | awk -F'"detail":"' '
    /supervisor_start/ {
        split($2, a, " ")
        w = a[1]
        sub("worker=/tmp/sbx/", "", w)
    }
    /worker_outcome/ {
        match($2, /outcome=[a-z_]+/)
        o = substr($2, RSTART + 8, RLENGTH - 8)
        printf "%-12s %s\n", w, o
    }'

exit $status