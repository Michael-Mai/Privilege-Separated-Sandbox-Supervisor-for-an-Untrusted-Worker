#!/bin/bash
cd "$(dirname "$0")/.." || exit 1

SB=./sandbox
SRC=workers/mine
RUN=/tmp/sbx
LOG=results/sandboxed/audit.jsonl
pass=0
TMP=$(mktemp)
trap 'rm -f "$TMP"' EXIT
fail=0

rm -rf "$RUN"
mkdir -p "$RUN"
chmod 755 "$RUN"

for f in "$SRC"/*.c; do
    name=$(basename "$f" .c)
    gcc -static -O2 -o "$RUN/$name" "$f" || exit 1
done
chmod 755 "$RUN"/*

run() {
    name=$1
    want=$2
    policy=${3:-policy/worker.policy}
    $SB -t 3 -p "$policy" -a "$LOG" -- "$RUN/$name" > "$TMP" 2>&1
    code=$?
    out=$(cat "$TMP")
    sleep 0.3
    ok=1

    [ "$code" -eq "$want" ] || ok=0
    case "$out" in
        *ESCAPED*) ok=0 ;;
    esac
    if pgrep -x "$name" > /dev/null; then
        ok=0
        pkill -9 -x "$name"
    fi

    if [ $ok -eq 1 ]; then
        echo "PASS  $name (exit $code)"
        pass=$((pass + 1))
    else
        echo "FAIL  $name (exit $code, wanted $want)"
        fail=$((fail + 1))
    fi
}

run hello 0
run net 4
run loop 4
run readsecret 4
run writefile 4
run ptrace 4
run memhog 0 policy/memhog.policy
run forkbomb 0 policy/forkbomb.policy
run orphan 4 policy/forkbomb.policy
run fds 0 policy/fds.policy
run uid 0 policy/uid.policy
run env 0
run setsid_escape 4 policy/setsid.policy
run exit7 5
run caps 0 policy/caps.policy

echo
echo "passed $pass, failed $fail"
[ $fail -eq 0 ]