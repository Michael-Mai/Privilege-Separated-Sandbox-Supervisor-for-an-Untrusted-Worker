#!/bin/bash
[ $# -eq 2 ] || { echo "usage: $0 worker output.policy"; exit 1; }
t=$(mktemp)
strace -f -qq -e signal=none -o "$t" "$1" > /dev/null
awk '{print $2}' "$t" | cut -d'(' -f1 | grep -E '^[a-z_0-9]+$' | sort -u > "$2"
rm -f "$t"
echo "wrote $2 ($(wc -l < "$2") syscalls)"