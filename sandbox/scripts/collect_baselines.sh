#!/bin/bash
cd "$(dirname "$0")/.." || exit 1

if [ "$(id -u)" -ne 0 ]; then
    echo "run with sudo: sudo ./scripts/collect_baselines.sh"
    exit 1
fi

RUN=/tmp/sbx
OUT=results/baseline
A=$OUT/attacks_unsandboxed.txt

[ -x "$RUN/hello" ] || { echo "run scripts/run_suite.sh first"; exit 1; }

mkdir -p "$OUT"
rm -f "$OUT"/*

{ uname -r; ldd --version | head -1; gcc --version | head -1; cat /proc/sys/kernel/core_pattern; } > "$OUT/env.txt"

for w in net readsecret writefile ptrace uid env caps; do
    echo "== $w" >> "$A"
    "$RUN/$w" 2>&1 | head -4 >> "$A"
done
rm -f /tmp/escape_marker

echo "== memhog" >> "$A"
"$RUN/memhog" 2>&1 | head -2 >> "$A"

echo "== forkbomb" >> "$A"
"$RUN/forkbomb" 2>&1 | head -2 >> "$A"
pkill -x forkbomb

echo "== fds (descriptor 3 opened by the shell)" >> "$A"
bash -c 'exec 3</etc/hostname; "$0"' "$RUN/fds" 2>&1 | head -2 >> "$A"

echo "== loop (no CPU limit, stopped by timeout after 2 s)" >> "$A"
timeout 2 "$RUN/loop"
echo "exit=$? (124 means it was still running)" >> "$A"

strace -f -qq -o "$OUT/hello_devnull_trace.txt" "$RUN/hello" > /dev/null
grep ioctl "$OUT/hello_devnull_trace.txt" > "$OUT/hello_devnull_ioctl_line.txt"
./sandbox -t 5 -p policy/worker.policy -a "$OUT/hello_devnull_audit.jsonl" -- "$RUN/hello" > /dev/null
echo "sandbox exit=$?" > "$OUT/hello_devnull_result.txt"

"$RUN/orphan" > /dev/null 2>&1 &
sleep 1
pgrep -a -x orphan > "$OUT/orphan_survivors_unsandboxed.txt"
pkill -9 -x orphan

coredumpctl list --no-pager > "$OUT/coredumps.txt" 2>&1

ls -la "$OUT"