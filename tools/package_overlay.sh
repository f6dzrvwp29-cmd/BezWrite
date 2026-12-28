#!/bin/sh
set -eu
# Run on the build Mac with ldid and dpkg-deb installed.
if [ "$#" -ne 2 ]; then
    echo "Usage: sh tools/package_overlay.sh /absolute/path/BezWriteOverlay.dylib rootless|rootful" >&2
    exit 2
fi
binary=$1
case "$2" in
    rootless) prefix=/var/jb; architecture=iphoneos-arm64 ;;
    rootful) prefix=; architecture=iphoneos-arm ;;
    *) echo "Choose rootless or rootful for your existing tweak-loader." >&2; exit 2 ;;
esac
[ -f "$binary" ] || { echo "Missing built dylib: $binary" >&2; exit 1; }
command -v ldid >/dev/null 2>&1 || { echo "ldid is required for local signing." >&2; exit 1; }
command -v dpkg-deb >/dev/null 2>&1 || { echo "dpkg-deb is required." >&2; exit 1; }
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
mkdir -p "$project_dir/.build"
stage=$(mktemp -d "$project_dir/.build/overlay-package.XXXXXX")
trap 'rm -rf "$stage"' EXIT HUP INT TERM
chmod 755 "$stage"
destination="$stage$prefix/Library/MobileSubstrate/DynamicLibraries"
mkdir -p "$destination" "$stage/DEBIAN"
cp "$binary" "$destination/BezWriteOverlay.dylib"
cp "$project_dir/ios/BezWriteOverlay.plist" "$destination/BezWriteOverlay.plist"
ldid -S "$destination/BezWriteOverlay.dylib"
cat > "$stage/DEBIAN/control" <<EOF
Package: dev.gotovoid.bezwrite.overlay
Name: BezWrite Overlay
Version: 0.4.0
Architecture: $architecture
Description: In-process read-only HUD for Standoff 2 build 183190.2
Maintainer: BezWrite
Section: Tweaks
EOF
chmod 755 "$destination/BezWriteOverlay.dylib"
chmod 644 "$destination/BezWriteOverlay.plist" "$stage/DEBIAN/control"
output="$project_dir/.build/BezWriteOverlay-0.4.0-$2.deb"
dpkg-deb --root-owner-group --build "$stage" "$output"
echo "$output"
