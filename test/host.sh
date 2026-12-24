#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
cpp="${RAILRUNTIME_PROTOCOL:-../protocol}/reference/cpp"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/check"; rmdir "$tmp"' EXIT
"${CXX:-c++}" -std=c++17 -fno-exceptions -fno-rtti -Wall -Wextra -Werror -pedantic \
    -I"$cpp" -Imain "$cpp/wire.cpp" "$cpp/control.cpp" main/simulation.cpp test/host.cpp test/profiles.cpp test/board.cpp test/operator_panel.cpp -o "$tmp/check"
"$tmp/check"
echo 'Host simulation passed'
