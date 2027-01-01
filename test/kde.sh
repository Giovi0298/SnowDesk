#!/bin/bash
# Avvia un vero Plasma 6 su uno schermo virtuale, installa SnowDesk e lo imposta. Uso: kde.sh wayland|x11
cd ~; MODE=$1; export XDG_RUNTIME_DIR=/tmp/run-prova LANG=C.UTF-8 LIBGL_ALWAYS_SOFTWARE=1 SNOWDESK_DEBUG=1 QT_FORCE_STDERR_LOGGING=1 XDG_CURRENT_DESKTOP=KDE KDE_FULL_SESSION=true KDE_SESSION_VERSION=6 XDG_SESSION_TYPE=$MODE; mkdir -p $XDG_RUNTIME_DIR ~/Desktop; chmod 700 $XDG_RUNTIME_DIR
tar xzf SnowDesk-KDE.tar.gz; for i in 1 2 3; do echo "prova $i" > ~/Desktop/nota$i.txt; done; mkdir -p ~/Desktop/cartella; printf '[Desktop Entry]\nType=Link\nName=Web\nIcon=internet-web-browser\nURL=https://kde.org\n' > ~/Desktop/web.desktop
cat > dentro.sh <<'S'
cd ~/SnowDesk-KDE && ./install.sh; F=~/.local/share/plasma/wallpapers/io.github.giovi0298.snowdesk/contents/ui/config.qml; ls $F; sed -i '$d' $F; echo 'Timer { running: true; interval: 4000; onTriggered: { let p = form; let s = "SNOWDESK config.qml"; while (p) { s += " | " + p + " " + p.height + "/" + p.implicitHeight; p = p.parent; } console.warn(s); } } }' >> $F; kbuildsycoca6 > /dev/null 2>&1; plasmashell --no-respawn > ~/ps.log 2>&1 & sleep 25
Q=$(command -v qdbus6 || ls /usr/lib/qt6/bin/qdbus)
$Q org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript 'desktops().forEach(d => { d.wallpaperPlugin = "io.github.giovi0298.snowdesk"; d.currentConfigGroup = ["Wallpaper", "io.github.giovi0298.snowdesk", "General"]; d.writeConfig("Snow", 280); d.writeConfig("SkiAmount", 2); d.reloadConfig(); print(d.wallpaperPlugin + " " + d.type); });'
if [ "$MODE" = x11 ]; then
  s() { import -window root /tmp/shots/$1.png; }
  sleep 70; s 1-desktop; ps -C plasmashell -o pcpu,rss
  X=$(grep -oE "prima icona [0-9]+,[0-9]+" ~/ps.log | tail -1 | grep -oE "[0-9]+,[0-9]+"); IX=${X%,*}; IY=${X#*,}; echo "icona $IX $IY"
  xdotool mousemove 300 820; for i in $(seq 1 60); do xdotool mousemove $((300+i*14)) 826; sleep .012; done; s 2-mouse
  xdotool mousemove $IX $IY; sleep .5; xdotool mousedown 1; for i in $(seq 1 70); do xdotool mousemove $((IX+i*6)) $((IY+i*2)); sleep .04; done; s 3-trascino-piano; xdotool mouseup 1; sleep 2; s 4-rilasciata
  xdotool mousemove 900 500 click 3; sleep 2; s 5-menu; xdotool mousemove_relative 60 14 click 1; sleep 12; s 6-impostazioni; xdotool mousemove 620 640; for i in $(seq 1 40); do xdotool click 5; sleep .1; done; sleep 1; s 7-impostazioni; W=$(xdotool search --name 'Desktop Folder Settings' | tail -1); xdotool windowsize $W 1100 800; sleep 2; s 7b-grande; xdotool mousemove 1000 700 click 1; for i in $(seq 1 24); do xdotool key Tab; sleep .1; done; sleep 1; s 7c-tab; xdotool key Escape; sleep 1
  for k in 1 2; do $Q org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript "desktops().forEach(d => { d.currentConfigGroup = ['Wallpaper', 'io.github.giovi0298.snowdesk', 'General']; d.writeConfig('Sky', $k); d.reloadConfig(); });"; sleep 6; s 8-cielo-$k; done
  konsole > /dev/null 2>&1 & sleep 8; xdotool key super+Page_Up; sleep 1; xdotool search --class konsole windowsize 100% 100% ; sleep 3; pkill konsole
else sleep 45; ps -C plasmashell -o pcpu,rss; fi
pgrep plasmashell > /dev/null && echo PLASMA-VIVO
S
cat > fuori.sh <<'S'
if [ "$MODE" = x11 ]; then Xvfb :7 -screen 0 1600x900x24 > /dev/null 2>&1 & sleep 2; export DISPLAY=:7 QT_QPA_PLATFORM=xcb; (kwin_x11 > ~/kwin.log 2>&1 &); sleep 5
else (kwin_wayland --virtual --width 1600 --height 900 --no-lockscreen --socket wayland-prova > ~/kwin.log 2>&1 &); sleep 6; export WAYLAND_DISPLAY=wayland-prova QT_QPA_PLATFORM=wayland; fi
export MODE; dbus-update-activation-environment --all; bash dentro.sh
S
export MODE; timeout -k 3 300 dbus-run-session -- bash fuori.sh > fuori.log 2>&1 < /dev/null; grep -vE "dbus-daemon|portal" fuori.log | tail -30; echo "--- kwin"; tail -6 kwin.log; echo "--- plasmashell"; grep -iE "SNOWDESK|Covered|config.qml" ps.log | tail -30
