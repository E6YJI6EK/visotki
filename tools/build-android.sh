#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/android-common.sh
mkdir -p Builds/Android "$cache/res/drawable-nodpi" "$cache/assets/Audio" "$cache/assets/licenses"
"$cc" -O2 -fPIC -DNDEBUG -I"$glue" -c "$glue/android_native_app_glue.c" -o "$cache/obj/glue.o"
objects=("${android_core[@]}" "$cache/obj/glue.o")
jobs_android=()
for f in Native/android/main.cpp Native/platform/{services,render,xr}.cpp; do
    objects+=("$cache/obj/$(basename "${f%.cpp}").o")
    android_compile "$f" & jobs_android+=("$!")
done
for pid in "${jobs_android[@]}"; do wait "$pid"; done
"$cxx" "${link[@]}" -Wl,-soname,libvisotki.so -o "$so/libvisotki.so" "${objects[@]}" "-L$so" -lopenxr_loader -landroid -llog -laaudio -lGLESv3 -lEGL
assets=Visotki/Assets/Visotki/Resources/Height
cp "$assets"/*.bytes "$cache/assets/"
cp "$assets/Audio/"*.wav "$cache/assets/Audio/"
cp tools/Inter-LICENSE.txt "$cache/assets/licenses/"
cp "$xr/META-INF/LICENSE" "$cache/assets/licenses/OpenXR.txt"
cp "$glue/NOTICE" "$cache/assets/licenses/Android.txt"
rsvg-convert -w 256 -h 256 tools/icon.svg -o "$cache/res/drawable-nodpi/icon.png"
"$bt/aapt2" compile --dir "$cache/res" -o "$cache/res.zip"
"$bt/aapt2" link -I "$sdk/platforms/android-36/android.jar" --manifest Native/android/AndroidManifest.xml \
    -o "$cache/base.apk" -A "$cache/assets" "$cache/res.zip"
python3 - "$cache" <<'PY'
from pathlib import Path
import sys,zipfile
cache=Path(sys.argv[1])
with zipfile.ZipFile(cache/"base.apk","a") as z:
    for so in sorted((cache/"lib/arm64-v8a").glob("*.so")):
        z.write(so,so.relative_to(cache),compress_type=zipfile.ZIP_STORED)
PY
"$bt/zipalign" -P 16 -f 4 "$cache/base.apk" "$cache/aligned.apk"
# Local development signing only, with the same key on subsequent runs.
key="$cache/development.keystore"
if [[ ! -e "$key" ]]; then
    (umask 077; "$JAVA_HOME/bin/keytool" -genkeypair -storetype PKCS12 -keystore "$key" -alias local \
      -storepass android -keypass android -keyalg RSA -keysize 3072 -validity 10000 -dname "CN=Visotki local development")
fi
apk=Builds/Android/Visotki.apk
"$bt/apksigner" sign --ks "$key" --ks-key-alias local --ks-pass pass:android --key-pass pass:android --v4-signing-enabled false --out "$apk" "$cache/aligned.apk"
"$bt/apksigner" verify --verbose "$apk"
"$bt/zipalign" -c -P 16 4 "$apk"
"$bt/aapt2" dump badging "$apk" | grep -E '^(package|native-code|launchable-activity|sdkVersion|targetSdkVersion)'
ls -lh "$apk"
