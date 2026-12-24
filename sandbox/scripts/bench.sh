#!/bin/bash
cd "$(dirname "$0")/.." || exit 1

if [ "$(id -u)" -ne 0 ]; then
    echo "run with sudo: sudo ./scripts/bench.sh"
    exit 1
fi

N=${1:-30}
RUN=/tmp/sbx
POL=policy/worker.policy
OUT=results/bench
CSV=$OUT/bench.csv
AUD=/tmp/bench_audit.jsonl

for w in rawhello sysloop; do
    [ -x "$RUN/$w" ] || { echo "missing $RUN/$w, run scripts/run_suite.sh first"; exit 1; }
done

mkdir -p "$OUT"

time_us() {
    local s e
    s=$(date +%s%N)
    "$@" > /dev/null 2>&1
    e=$(date +%s%N)
    echo $(( (e - s) / 1000 ))
}

direct() {
    time_us "$RUN/$1"
}

boxed() {
    time_us ./sandbox -t 10 -p "$POL" -a "$AUD" -- "$RUN/$1"
}

echo "workload,mode,run,microseconds" > "$CSV"

for w in rawhello sysloop; do
    for i in 1 2 3; do
        direct "$w" > /dev/null
        boxed "$w" > /dev/null
    done
    for i in $(seq 1 "$N"); do
        echo "$w,direct,$i,$(direct "$w")" >> "$CSV"
        echo "$w,sandboxed,$i,$(boxed "$w")" >> "$CSV"
    done
done

summary() {
    grep "^$1,$2," "$CSV" | cut -d, -f4 | sort -n | awk -v w="$1" -v m="$2" '
        { a[NR] = $1; s += $1 }
        END {
            med = (NR % 2) ? a[(NR + 1) / 2] : (a[NR / 2] + a[NR / 2 + 1]) / 2
            printf "%-8s %-10s n=%d  median=%8.2f ms  min=%8.2f  max=%8.2f  mean=%8.2f\n",
                   w, m, NR, med / 1000, a[1] / 1000, a[NR] / 1000, s / NR / 1000
        }'
}

echo
for w in rawhello sysloop; do
    summary "$w" direct
    summary "$w" sandboxed
    echo
done
echo "raw data: $CSV"