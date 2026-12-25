#!/bin/bash
set -e
cd "$(dirname "$0")/.."

if [ "$(id -u)" -ne 0 ]; then
    echo "run with sudo: sudo ./scripts/setup.sh"
    exit 1
fi

need=5.11
have=$(uname -r | cut -d- -f1)
if [ "$(printf '%s\n%s\n' "$need" "$have" | sort -V | head -1)" != "$need" ]; then
    echo "kernel $have is older than $need, close_range is unavailable"
    exit 1
fi

if command -v pacman > /dev/null; then
    pacman -S --needed --noconfirm base-devel libseccomp strace util-linux procps-ng
elif command -v apt-get > /dev/null; then
    apt-get update
    apt-get install -y build-essential libseccomp-dev strace util-linux procps
elif command -v dnf > /dev/null; then
    dnf install -y gcc make libseccomp-devel glibc-static strace util-linux procps-ng
else
    echo "unsupported distribution: install gcc, make, libseccomp headers, strace and procps by hand"
    exit 1
fi

make clean
make
mkdir -p results/sandboxed results/bench
{ uname -r; ldd --version | head -1; cat /proc/sys/kernel/core_pattern; gcc --version | head -1; } > results/env.txt

./scripts/run_suite.sh