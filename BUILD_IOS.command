#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
sdk=${1:-iphoneos}
case "$sdk" in
  iphoneos) architecture='arm64;arm64e' ;;
  iphonesimulator) architecture=$(uname -m) ;;
  *) echo "Запуск: ./BUILD_IOS.command [iphoneos|iphonesimulator]" >&2; exit 2 ;;
esac
command -v cmake >/dev/null 2>&1 || { echo "Нужен CMake версии 3.24 или новее." >&2; exit 1; }
command -v xcodebuild >/dev/null 2>&1 || { echo "Нужен Xcode с выбранным iOS SDK." >&2; exit 1; }
xcrun --sdk "$sdk" --show-sdk-path >/dev/null
build_dir="$project_dir/build-$sdk"
cmake -S "$project_dir" -B "$build_dir" -G Xcode \
  -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT="$sdk" \
  -DCMAKE_OSX_ARCHITECTURES="$architecture" -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0
cmake --build "$build_dir" --config Release --target BezWrite -- CODE_SIGNING_ALLOWED=NO ONLY_ACTIVE_ARCH=NO
if [ "$sdk" = iphoneos ]; then
  app_path="$build_dir/Release-iphoneos/BezWrite.app"
  xcrun lipo "$app_path/BezWrite" -verify_arch arm64 arm64e
  codesign --force --sign - --entitlements "$project_dir/ios/BezWrite.entitlements" "$app_path"
  codesign --verify --strict "$app_path"
  python3 "$project_dir/tools/package_app.py" "$app_path" "$project_dir/dist" --require-universal
  echo "TIPA сформирован в $project_dir/dist. Возможность запуска определяется установленной средой и политикой iOS."
fi

