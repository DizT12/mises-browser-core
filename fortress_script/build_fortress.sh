#!/usr/bin/env bash
# Build Fortress Browser dari fork DizT12/mises-browser-core
# Usage: bash build_fortress.sh [--target arm64|x86] [--release|--debug]
set -euo pipefail

TARGET="arm64"
BUILD_TYPE="release"
for arg in "$@"; do
  case "$arg" in
    --target=x86) TARGET="x86" ;;
    --debug) BUILD_TYPE="debug" ;;
  esac
done

OUT="out/${TARGET}-${BUILD_TYPE}"
GN_TARGET_CPU="${TARGET}"
if [ "$TARGET" = "x86" ]; then GN_TARGET_CPU="x86"; fi

echo "[1/4] Sync lists"
bash script/fetch_lists.sh

echo "[2/4] Install fortress components"
mkdir -p src/components
cp -r chromium_src/components/fortress_shield src/components/

echo "[3/4] Build"
if [ "$BUILD_TYPE" = "release" ]; then
  yarn build Release --target_os android --target_arch "$GN_TARGET_CPU"
else
  yarn build Debug --target_os android --target_arch "$GN_TARGET_CPU"
fi

echo "[4/4] APK output:"
ls -lh "$OUT"/apks/*.apk 2>/dev/null || find out -name '*.apk' -newer package.json 2>/dev/null
echo "Selesai. Upload: gh release create fortress-v1 out/apks/*.apk"
