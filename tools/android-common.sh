#!/usr/bin/env bash
# Sourced at the repository root.
set -euo pipefail
editor="${UNITY_EDITOR_DIR:-$HOME/Unity/Hub/Editor/6000.7.1f1/Editor}"
player="$editor/Data/PlaybackEngines/AndroidPlayer"
export JAVA_HOME="${VISOTKI_JAVA_HOME:-$player/OpenJDK}"
ndk="${VISOTKI_NDK:-$player/NDK}"
sdk="${VISOTKI_SDK:-$player/SDK}"
bt="$sdk/build-tools/36.0.0"
glue="$ndk/sources/android/native_app_glue"
llvm="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin"
cc="$llvm/aarch64-linux-android29-clang"
cxx="$cc++"
cache=BuildCache/android
so="$cache/lib/arm64-v8a"
mkdir -p "$so" "$cache/obj"
# Some Hub extraction paths still contain an extra android-ndk-r27c directory.
# Keep the editor installation untouched and use the real compiler in that case.
if [[ ! -x "$llvm/clang++" || ! -x "$llvm/ld.lld" ]]; then
    mkdir -p "$cache/bin"
    ln -sfn "$llvm/lld" "$cache/bin/ld.lld"
    for mode in gcc g++; do
        cat > "$cache/bin/$mode" <<EOF
#!/usr/bin/env bash
exec "$llvm/clang-18" --driver-mode="$mode" --target=aarch64-linux-android29 -B"$PWD/$cache/bin" "\$@"
EOF
        chmod +x "$cache/bin/$mode"
    done
    cc="$cache/bin/gcc"
    cxx="$cache/bin/g++"
fi
xr="$cache/xr"
pkg="${VISOTKI_XR_PACKAGE:-$editor/Data/Resources/PackageManager/Editor/com.unity.xr.openxr-1.19.0.tgz}"
test -f "$pkg" || { echo "Не найден пакет OpenXR в $pkg" >&2; exit 1; }
if [[ ! -s "$xr/prefab/modules/headers/include/openxr/openxr.h" || "$pkg" -nt "$xr/openxr_loader.aar" ]]; then
    mkdir -p "$xr"
    tar -xOf "$pkg" package/RuntimeLoaders/android/openxr_loader.aar > "$xr/openxr_loader.aar"
    unzip -oq "$xr/openxr_loader.aar" "jni/arm64-v8a/*" "prefab/modules/headers/*" "META-INF/LICENSE" -d "$xr"
fi
cp "$xr/jni/arm64-v8a/libopenxr_loader.so" "$so/"
flags=(-std=c++17 -O3 -fPIC -ffunction-sections -fdata-sections -fvisibility=hidden -fvisibility-inlines-hidden -DNDEBUG -Wall -Wextra -Wno-missing-field-initializers -INative "-I$glue" "-I$xr/prefab/modules/headers/include")
link=(-shared -static-libstdc++ -Wl,--no-undefined,-z,max-page-size=16384,--gc-sections,--exclude-libs,ALL -Wl,-s)
android_compile() {
    local src="$1"
    local o="$cache/obj/$(basename "${src%.cpp}").o"
    if [[ ! -s "$o" || "$src" -nt "$o" || tools/android-common.sh -nt "$o" ]] ||
        [[ -n "$(find Native -type f \( -name '*.hpp' -o -name '*.inc' \) -newer "$o" -print -quit)" ]]; then
        "$cxx" "${flags[@]}" -c "$src" -o "$o"
    fi
}
android_core=()
jobs_android=()
for f in Native/core/*.cpp; do
    android_core+=("$cache/obj/$(basename "${f%.cpp}").o")
    android_compile "$f" & jobs_android+=("$!")
done
for pid in "${jobs_android[@]}"; do wait "$pid"; done
