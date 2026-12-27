#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/linux-common.sh
compile Native/platform/services.cpp
"$cc" -std=c++17 -O2 -Wall -Wextra -Wno-missing-field-initializers -INative -DVISOTKI_XR_FIXTURE Native/platform/xr.cpp Native/tests/stereo.cpp \
    "${core[@]}" BuildCache/linux/services.o "${graphics[@]}" -lpng -o BuildCache/check-stereo
EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 BuildCache/check-stereo
