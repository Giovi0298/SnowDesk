#!/bin/sh
# Compila SnowDesk.app (Intel e Apple Silicon) e prepara dist/SnowDesk-Mac.zip. Serve Xcode o i suoi strumenti a riga di comando.
# Builds SnowDesk.app (Intel and Apple Silicon) and dist/SnowDesk-Mac.zip. Needs Xcode or its command line tools.
set -e
cd "$(dirname "$0")"; V=$(tr -d '[:space:]' < ../VERSION); A=../dist/SnowDesk.app; rm -rf "$A"; mkdir -p "$A/Contents/MacOS" "$A/Contents/Resources"
clang++ -std=c++17 -O2 -fobjc-arc -arch arm64 -arch x86_64 -mmacosx-version-min=11.0 -I../src main.mm -o "$A/Contents/MacOS/SnowDesk" \
  -framework Cocoa -framework QuartzCore -framework Carbon -framework UniformTypeIdentifiers -weak_framework ServiceManagement
sed "s/@VERSION@/$V/g" Info.plist > "$A/Contents/Info.plist"; cp ../LICENSE "$A/Contents/Resources/"
I=$(mktemp -d)/SnowDesk.iconset; mkdir -p "$I"
for s in 16 32 128 256 512; do sips -z $s $s icon.png --out "$I/icon_${s}x$s.png" > /dev/null; d=$((s * 2)); sips -z $d $d icon.png --out "$I/icon_${s}x$s@2x.png" > /dev/null; done
iconutil -c icns "$I" -o "$A/Contents/Resources/SnowDesk.icns"
codesign --force -s - "$A"          # firma locale: senza un account Apple a pagamento non se ne puo' avere una riconosciuta
ditto -c -k --keepParent "$A" ../dist/SnowDesk-Mac.zip; ls -la ../dist/SnowDesk-Mac.zip; lipo -info "$A/Contents/MacOS/SnowDesk"
