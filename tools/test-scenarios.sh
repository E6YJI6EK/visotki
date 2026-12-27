#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/linux-common.sh
"$cc" -std=c++17 -O2 -Wall -Wextra -INative Native/tests/scenarios.cpp "${core[@]}" -o BuildCache/scenarios
BuildCache/scenarios "$@"
