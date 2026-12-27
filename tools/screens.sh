#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/linux-common.sh
export EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1
mode=${1:-pc}
if [[ "$mode" == es ]]; then
    "$cc" -std=c++17 -O2 -INative -DVISOTKI_GLES Native/tests/screens.cpp "${core[@]}" Native/platform/render.cpp -lepoxy -lpng -o BuildCache/check-es
    BuildCache/check-es "$@"
else
    "$cc" -std=c++17 -O2 -INative Native/tests/screens.cpp "${core[@]}" "${graphics[@]}" -lpng -o BuildCache/screenshots
    BuildCache/screenshots "$@"
fi
