#!/usr/bin/env bash
# Run from the repository root.
set -euo pipefail
mkdir -p BuildCache/linux
cc="${CXX:-g++}"
common=(-std=c++17 -O2 -g0 -fPIC -fvisibility=hidden -Wall -Wextra -Wpedantic -Wno-missing-field-initializers -INative -MMD -MP)
compile() {
    local src="$1"
    local o="BuildCache/linux/$(basename "${src%.cpp}").o"
    if [[ ! -s "$o" || "$src" -nt "$o" || tools/linux-common.sh -nt "$o" ]] ||
        [[ -n "$(find Native -type f \( -name '*.hpp' -o -name '*.inc' \) -newer "$o" -print -quit)" ]]; then
        "$cc" "${common[@]}" -c "$src" -o "$o"
    fi
}
jobs_linux=()
for f in Native/core/*.cpp Native/platform/render.cpp; do compile "$f" & jobs_linux+=("$!"); done
for job in "${jobs_linux[@]}"; do wait "$job"; done
core=()
for f in Native/core/*.cpp; do core+=("BuildCache/linux/$(basename "${f%.cpp}").o"); done
graphics=(BuildCache/linux/render.o -lepoxy)
