#!/bin/sh
# Packs the Windows release zip from build/windows: sh4-pc.exe, SDL2.dll, README.txt and recomplauncher.json
# at the top of the zip. Run tools/build-windows.sh first. The version comes from src/pc/updater.h.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
VER=$(sed -n 's/^#define PORT_VERSION "\(.*\)"/\1/p' "$ROOT/src/pc/updater.h")
[ -n "$VER" ] || { echo "PORT_VERSION not found in src/pc/updater.h" >&2; exit 1; }
NAME="sh4-pc-$VER-Windows-x64"
OUT=$ROOT/build/windows
DIST=$ROOT/dist
[ -f "$OUT/sh4-pc.exe" ] || { echo "missing $OUT/sh4-pc.exe: run tools/build-windows.sh first" >&2; exit 1; }
[ -f "$OUT/SDL2.dll" ] || { echo "missing $OUT/SDL2.dll: run tools/build-windows.sh first" >&2; exit 1; }
[ -f "$DIST/README.txt" ] || { echo "missing $DIST/README.txt" >&2; exit 1; }
[ -f "$ROOT/recomplauncher.json" ] || { echo "missing recomplauncher.json" >&2; exit 1; }
mkdir -p "$DIST"
python - "$OUT" "$DIST/README.txt" "$ROOT/recomplauncher.json" "$DIST/$NAME.zip" <<'PY'
import os, sys, zipfile
out = sys.argv[1]
files = [
    ("sh4-pc.exe", os.path.join(out, "sh4-pc.exe")),
    ("SDL2.dll", os.path.join(out, "SDL2.dll")),
    ("README.txt", sys.argv[2]),
    ("recomplauncher.json", sys.argv[3]),
]
dest = sys.argv[4]
if os.path.exists(dest):
    os.remove(dest)
with zipfile.ZipFile(dest, "w", zipfile.ZIP_DEFLATED) as z:
    for name, path in files:
        z.write(path, name)
print(dest)
PY
