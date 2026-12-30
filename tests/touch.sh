#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
# Exclude only the hardware-specific LCD setup following the touch driver.
sed '/^constexpr uint8_t panelMHz/,$d' SportingChance/Panel.h > "$work/touch_under_test.h"
c++ -std=c++17 -I"$work" tests/touch.cpp -o "$work/check"
"$work/check"
