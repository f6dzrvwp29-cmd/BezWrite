#!/bin/sh
set -eu
if [ "$#" -ne 2 ]; then
    echo "Usage: sh tools/package_overlay.sh /absolute/path/BezWriteOverlay.dylib rootless|rootful" >&2
    exit 2
fi
binary=$1
case "$2" in rootless|rootful) ;; *) echo "Choose rootless or rootful." >&2; exit 2 ;; esac
[ -f "$binary" ] || { echo "Missing built dylib: $binary" >&2; exit 1; }
command -v python3 >/dev/null 2>&1 || { echo "Python 3 is required." >&2; exit 1; }
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
mkdir -p "$project_dir/.build"
stage=$(mktemp -d "$project_dir/.build/overlay-package.XXXXXX")
trap 'rm -rf "$stage"' EXIT HUP INT TERM
cp "$binary" "$stage/BezWriteOverlay.dylib"
if command -v codesign >/dev/null 2>&1; then
    codesign --force --sign - "$stage/BezWriteOverlay.dylib"
    codesign --verify --strict "$stage/BezWriteOverlay.dylib"
elif command -v ldid >/dev/null 2>&1; then
    ldid -S "$stage/BezWriteOverlay.dylib"
else
    echo "A local signing tool (codesign on Mac, or ldid) is required." >&2
    exit 1
fi
output="$project_dir/.build/BezWriteOverlay-0.4.0-$2.deb"
python3 "$project_dir/tools/build_deb.py" "$stage/BezWriteOverlay.dylib" "$project_dir/ios/BezWriteOverlay.plist" "$2" "$output"
