#!/bin/bash
# Prova su un Mac di GitHub: avvia l'app, fotografa la Scrivania, muove il mouse e trascina un'icona.
mkdir -p shots ~/Desktop; sw_vers -productVersion; uname -m
for i in 1 2 3; do echo "prova $i" > ~/Desktop/nota$i.txt; done; mkdir -p ~/Desktop/cartella; defaults write com.apple.finder CreateDesktop -bool true; killall Finder; sleep 4
B=io.github.giovi0298.snowdesk; defaults write $B started -bool true; defaults write $B snow -int 280; defaults write $B skiAmount -int 2
s() { screencapture -x shots/$1.png; }
s 0-prima; SNOWDESK_DEBUG=1 ./dist/SnowDesk.app/Contents/MacOS/SnowDesk > app.log 2>&1 & P=$!; sleep 60; s 1-desktop; ps -o %cpu,rss -p $P
cat > m.swift <<'S'
import CoreGraphics
import Foundation
func e(_ t: CGEventType, _ x: Double, _ y: Double) { CGEvent(mouseEventSource: nil, mouseType: t, mouseCursorPosition: CGPoint(x: x, y: y), mouseButton: .left)?.post(tap: .cghidEventTap); usleep(14000) }
if CommandLine.arguments.last == "giu" { e(.mouseMoved, 400, 500); for _ in 0..<60 { CGEvent(scrollWheelEvent2Source: nil, units: .line, wheelCount: 1, wheel1: -4, wheel2: 0, wheel3: 0)?.post(tap: .cghidEventTap); usleep(20000) }; exit(0) }
let a = CommandLine.arguments.dropFirst().compactMap { Double($0) }
if a.count == 3 { for i in 0..<70 { e(.mouseMoved, a[0] + Double(i) * (a[2] - a[0]) / 70, a[1]) } }
else { e(.mouseMoved, a[0], a[1]); usleep(300000); e(.leftMouseDown, a[0], a[1]); usleep(200000); for i in 1...150 { e(.leftMouseDragged, a[0] + Double(i) * (a[2] - a[0]) / 150, a[1] + Double(i) * (a[3] - a[1]) / 150) }; usleep(300000); e(.leftMouseUp, a[2], a[3]) }
S
swiftc -O m.swift -o m 2>&1 | tail -3
BY=$(grep -oE "base [0-9]+ scala [0-9.]+" app.log | head -1 | awk '{printf "%d", $2/$4-8}'); ./m 200 $BY 900; s 2-mouse
XY=$(grep -A9 "icone" app.log | grep "cartella 1" | tail -1 | grep -oE "[0-9]+,[0-9]+" | head -1); echo "base $BY cartella $XY"; [ -n "$XY" ] && ./m ${XY%,*} ${XY#*,} $((${XY%,*} - 320)) $((${XY#*,} + 120)) & sleep 2.2; s 3-trascino; wait %2 2>/dev/null; sleep 3; s 4-rilasciata
defaults write $B sky -int 1; sleep 1; defaults write $B started -bool false; kill $P; sleep 1; (SNOWDESK_DEBUG=1 ./dist/SnowDesk.app/Contents/MacOS/SnowDesk > app2.log 2>&1 &) ; sleep 6; s 5-impostazioni; ./m giu; sleep 1; s 6-impostazioni
pgrep SnowDesk > /dev/null && echo MAC-VIVO; cat app.log | head -40; ls ~/Library/Logs/DiagnosticReports 2>/dev/null | grep -i snow; killall SnowDesk
python3 -m venv v && v/bin/pip install -q pillow && v/bin/python - <<'P'
import base64,glob,io
from PIL import Image
for f in sorted(glob.glob('shots/*.png')):
    im=Image.open(f).convert('RGB'); im.thumbnail((1200,900)); b=io.BytesIO(); im.save(b,'JPEG',quality=74); d=base64.b64encode(b.getvalue()).decode()
    for k in range(0,len(d),6000): print('@@IMG',f[6:-4],d[k:k+6000])
P
