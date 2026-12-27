#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source tools/linux-common.sh
dir=Builds/Linux
assets=Visotki/Assets/Visotki/Resources/Height
mkdir -p "$dir/data/Audio"
cp "$assets"/*.bytes "$dir/data/"
cp "$assets/Audio/"*.wav "$dir/data/Audio/"
cp tools/Inter-LICENSE.txt "$dir/data/"
rsvg-convert -w 128 -h 128 tools/icon.svg -o "$dir/icon.png"
python3 -c 'from PIL import Image;from pathlib import Path;p=Path("Builds/Linux");(p/"data/icon.rgba").write_bytes(Image.open(p/"icon.png").convert("RGBA").tobytes())'
jobs_linux=()
for f in Native/platform/{services,xr,linux}.cpp; do compile "$f" & jobs_linux+=("$!"); done
for job in "${jobs_linux[@]}"; do wait "$job"; done
"$cc" "${core[@]}" BuildCache/linux/{services,xr,linux}.o "${graphics[@]}" -lSDL2 -lopenxr_loader -lX11 -pthread -o "$dir/Visotki"
cat > "$dir/start.sh" <<'SH'
#!/usr/bin/env bash
cd "$(dirname "$0")" || exit 1
exec ./Visotki "$@"
SH
cat > "$dir/vr.sh" <<'SH'
#!/usr/bin/env bash
cd "$(dirname "$0")" || exit 1
exec ./Visotki --vr "$@"
SH
chmod +x "$dir"/{start,vr}.sh
ls -lh "$dir/Visotki"
