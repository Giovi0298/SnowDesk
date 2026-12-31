#!/bin/sh
# Compila SnowDesk.exe da Linux o macOS / Builds SnowDesk.exe from Linux or macOS.
# Serve Zig / needs Zig:  pip install ziglang==0.17.1
set -e
cd "$(dirname "$0")/src"
mkdir -p ../dist
V=$(tr -d "[:space:]" < ../VERSION)
${ZIG:-python3 -m ziglang} c++ -target x86_64-windows-gnu -s -O2 -std=c++17 -municode -mwindows "-DSNOWDESK_VERSION=\"$V\"" main.cpp app.rc -o ../dist/SnowDesk.exe \
  -lgdi32 -lgdiplus -lole32 -loleaut32 -lshell32 -luuid -lwinmm -ladvapi32 -luser32 "$@"
