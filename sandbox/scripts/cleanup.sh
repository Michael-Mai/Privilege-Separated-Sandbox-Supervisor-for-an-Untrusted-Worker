#!/bin/sh

set -e

find /sys/fs/cgroup -maxdepth 1 -type d -name 'sandbox-*' -empty -exec rmdir {} \; 2>/dev/null || true
pkill -f 'sandbox.*(/bin/sleep|/usr/bin/unshare)' 2>/dev/null || true
rm -rf lab-data
