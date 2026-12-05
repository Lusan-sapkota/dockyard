#!/bin/sh
# Builds, tests and packages Dockyard inside an Ubuntu or Fedora container: build-package.sh <output dir>
set -eu
out=${1:?usage: build-package.sh <output dir>}
if command -v apt-get >/dev/null; then
    export DEBIAN_FRONTEND=noninteractive
    apt-get update -qq
    apt-get install -y -qq cmake ninja-build g++ git file dpkg-dev libssl-dev qt6-base-dev qt6-declarative-dev \
        qt6-declarative-dev-tools qt6-svg-dev qml6-module-qttest >/dev/null
    generators="DEB TGZ"
else
    dnf install -y -q cmake ninja-build gcc-c++ git rpm-build openssl-devel qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtsvg-devel
    generators="RPM"
fi
git config --global --add safe.directory "$PWD"
cmake -S . -B /tmp/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build /tmp/build
QT_QPA_PLATFORM=offscreen ctest --test-dir /tmp/build --output-on-failure
for generator in $generators; do (cd /tmp/build && cpack -G "$generator"); done
mkdir -p "$out"
cp /tmp/build/*.deb /tmp/build/*.rpm /tmp/build/*.tar.gz "$out" 2>/dev/null || true
ls -l "$out"
