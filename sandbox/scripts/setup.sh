#!/bin/sh
set -e

if command -v pacman >/dev/null 2>&1; then
    sudo pacman -S --needed base-devel libseccomp
elif command -v apt-get >/dev/null 2>&1; then
    sudo apt-get update
    sudo apt-get install -y build-essential libseccomp-dev
elif command -v dnf >/dev/null 2>&1; then
    sudo dnf install -y gcc make libseccomp-devel
else
    echo "Install gcc, make, and libseccomp development headers manually." >&2
    exit 1
fi
