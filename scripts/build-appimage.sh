#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build-appimage}"
APPDIR="${APPDIR:-$ROOT_DIR/AppDir}"
LINUXDEPLOY="${LINUXDEPLOY:-$ROOT_DIR/linuxdeploy-x86_64.AppImage}"

if [[ ! -x "$LINUXDEPLOY" ]]; then
    echo "Не найден исполняемый linuxdeploy: $LINUXDEPLOY" >&2
    echo "Скачайте linuxdeploy для x86_64 и задайте переменную LINUXDEPLOY." >&2
    exit 1
fi

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" --parallel

rm -rf "$APPDIR"
mkdir -p "$APPDIR"

"$LINUXDEPLOY" \
    --appdir "$APPDIR" \
    --executable "$BUILD_DIR/ChristmasDesktop" \
    --desktop-file "$ROOT_DIR/packaging/linux/christmasdesktop.desktop" \
    --icon-file "$ROOT_DIR/packaging/linux/christmasdesktop.svg" \
    --output appimage

echo
echo "AppImage сборка завершена. Ищи файл ChristmasDesktop*.AppImage в каталоге проекта."
