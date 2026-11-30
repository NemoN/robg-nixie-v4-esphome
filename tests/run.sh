#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
component=esphome/components/robg_nixie
"${CC:-cc}" -std=c99 -Wall -Wextra -Werror -I"$component" \
  "$component/clock.c" tests/test_clock.c -o "$work/test-clock"
"$work/test-clock"
