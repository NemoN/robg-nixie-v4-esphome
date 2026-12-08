#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
component=esphome/components/robg_nixie
"${CC:-cc}" -std=c99 -Wall -Wextra -Werror -I"$component" \
  "$component/clock.c" tests/test_clock.c -o "$work/test-clock"
"$work/test-clock"

"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I"$component" tests/test_countdown.cpp -o "$work/test-countdown"
"$work/test-countdown"
echo "Countdown timing and all four digits passed"

# Only register writes and ROM delays need stand-ins for the scan test.
mkdir -p "$work/include/soc"
for header in esp_attr.h esp_rom_sys.h soc/gpio_reg.h soc/soc.h; do
  touch "$work/include/$header"
done
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I"$work/include" -I"$component" \
  tests/test_scan.cpp -o "$work/test-scan"
"$work/test-scan"
echo "GPIO scan tests passed for both separator variants"
