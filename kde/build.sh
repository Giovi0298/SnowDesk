#!/bin/sh
# Compila il plugin e prepara dist/SnowDesk-KDE.tar.gz. Servono cmake, un compilatore C++17 e Qt 6 (Quick) per sviluppo.
# Builds the plugin and dist/SnowDesk-KDE.tar.gz. Needs cmake, a C++17 compiler and the Qt 6 (Quick) development files.
set -e
cd "$(dirname "$0")"
V=$(tr -d '[:space:]' < ../VERSION); B=$(mktemp -d)
cmake -S plugin -B "$B/b" "$@" && cmake --build "$B/b" -j "$(nproc)"
mkdir -p "$B/SnowDesk-KDE" ../dist
cp -r package install.sh ../LICENSE "$B/SnowDesk-KDE/"
sed -i "s/@VERSION@/$V/g" "$B/SnowDesk-KDE/package/metadata.json" "$B/SnowDesk-KDE/package/contents/ui/config.qml"
strip --strip-unneeded "$B/SnowDesk-KDE/package/contents/ui/engine/"*.so 2> /dev/null || true
tar -C "$B" -czf ../dist/SnowDesk-KDE.tar.gz SnowDesk-KDE
rm -rf "$B"; ls -la ../dist/SnowDesk-KDE.tar.gz
