#!/bin/sh
# Bundles a configured and built tree into an AppImage: build-appimage.sh <build dir> <output dir>
set -eu
build=${1:?usage: build-appimage.sh <build dir> <output dir>}
out=${2:?usage: build-appimage.sh <build dir> <output dir>}
version=$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' "$build/CMakeCache.txt")
tools=$(mktemp -d)
base=https://github.com/linuxdeploy
wget -q -O "$tools/linuxdeploy" "$base/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage"
wget -q -O "$tools/linuxdeploy-plugin-qt" "$base/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage"
chmod +x "$tools"/*
rm -rf "$build/AppDir"
DESTDIR="$build/AppDir" cmake --install "$build"
mkdir -p "$out"
export APPIMAGE_EXTRACT_AND_RUN=1 QML_SOURCES_PATHS="$PWD/qml" PATH="$tools:$PATH"
export LDAI_OUTPUT="$out/dockyard-$version-x86_64.AppImage"
export OUTPUT="$LDAI_OUTPUT"
linuxdeploy --appdir "$build/AppDir" --plugin qt --output appimage
ls -l "$out"
