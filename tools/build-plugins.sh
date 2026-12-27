#!/usr/bin/env bash
# Build the same gameplay library for the Linux editor and Unity IL2CPP / Android.
set -euo pipefail
cd "$(dirname "$0")/.."
dest=Visotki/Assets/Plugins
mkdir -p "$dest/x86_64" "$dest/Android/arm64-v8a"
source tools/linux-common.sh
compile Native/unity/bridge.cpp
"$cc" -shared -Wl,--no-undefined,-soname,libvisotki_core.so "${core[@]}" BuildCache/linux/bridge.o -o BuildCache/linux/libvisotki_core.so
cp BuildCache/linux/libvisotki_core.so "$dest/x86_64/libvisotki_core.so"
if [[ "${1:-all}" != "--linux" ]]; then
    source tools/android-common.sh
    android_compile Native/unity/bridge.cpp
    "$cxx" "${link[@]}" -Wl,-soname,libvisotki_core.so "${android_core[@]}" "$cache/obj/bridge.o" -o "$cache/libvisotki_core.so"
    cp "$cache/libvisotki_core.so" "$dest/Android/arm64-v8a/libvisotki_core.so"
fi
