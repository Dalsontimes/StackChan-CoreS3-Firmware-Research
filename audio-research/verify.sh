#!/bin/sh
# Host-only checks. Does not access a serial port, device, or network.
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"${CC:-cc}" -std=gnu11 -O2 -pthread test_r23.c -o "$tmp/test-fifo"
"$tmp/test-fifo"
"${CC:-cc}" -std=gnu11 -O2 -fsanitize=address,undefined test_r25.c -lm -o "$tmp/test-tempo"
"$tmp/test-tempo"
