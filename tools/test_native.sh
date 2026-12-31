#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
sk=firmware/PrintDeck_V10_0_Alpha1
${CXX:-g++} -std=c++11 -Wall -Wextra -Werror -I"$sk" -Iconfig/tft tests/test_core.cpp "$sk/src/core/TelemetryRules.cpp" -o "$tmp/test_core"
"$tmp/test_core"
${CXX:-g++} -std=c++11 -Wall -Wextra -Werror -I"$sk" tests/test_assets.cpp -o "$tmp/test_assets"
"$tmp/test_assets"
