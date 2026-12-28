#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
sdk=${1:-iphoneos}
case "$sdk" in
  iphoneos) architecture=arm64 ;;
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
cmake --build "$build_dir" --config Release --target BezWrite BezWriteOverlay -- CODE_SIGNING_ALLOWED=NO
echo "Сборка без подписи завершена. Для установки настройте свою подпись в $build_dir/BezWrite.xcodeproj."

echo "Модуль HUD: $build_dir/Release-$sdk/BezWriteOverlay.dylib (требует подписи и установки через существующий tweak-loader)."
