#!/bin/bash
# Avvia un vero Plasma 6 su uno schermo virtuale, installa SnowDesk, lo imposta e fotografa il desktop.
cd ~; export XDG_RUNTIME_DIR=/tmp/run-prova LANG=C.UTF-8 QT_QUICK_BACKEND= LIBGL_ALWAYS_SOFTWARE=1 SNOWDESK_DEBUG=1 XDG_CURRENT_DESKTOP=KDE KDE_FULL_SESSION=true KDE_SESSION_VERSION=6 XDG_SESSION_TYPE=wayland; mkdir -p $XDG_RUNTIME_DIR ~/Desktop; chmod 700 $XDG_RUNTIME_DIR
tar xzf SnowDesk-KDE.tar.gz; for i in 1 2 3; do echo "prova $i" > ~/Desktop/nota$i.txt; done; mkdir -p ~/Desktop/cartella; printf '[Desktop Entry]\nType=Link\nName=Web\nIcon=internet-web-browser\nURL=https://kde.org\n' > ~/Desktop/web.desktop
cat > dentro.sh <<'S'
cd ~/SnowDesk-KDE && ./install.sh; kpackagetool6 -t Plasma/Wallpaper -l 2>/dev/null | grep -i snow
kbuildsycoca6 > /dev/null 2>&1; plasmashell --no-respawn > /tmp/shots/ps.log 2>&1 & sleep 25
Q=$(command -v qdbus6 || echo /usr/lib/qt6/bin/qdbus)
$Q org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript 'desktops().forEach(d => { d.wallpaperPlugin = "io.github.giovi0298.snowdesk"; d.currentConfigGroup = ["Wallpaper", "io.github.giovi0298.snowdesk", "General"]; d.writeConfig("Snow", 280); d.writeConfig("SkiAmount", 2); d.reloadConfig(); print(d.wallpaperPlugin + " " + d.type); });'
sleep 48; ps -C plasmashell -o pcpu,rss,etime
konsole --fullscreen > /dev/null 2>&1 & sleep 26; pkill konsole; sleep 2; pgrep plasmashell > /dev/null && echo PLASMA-VIVO
S
chmod +x dentro.sh; timeout 200 dbus-run-session -- kwin_wayland --virtual --width 1600 --height 900 --no-lockscreen --exit-with-session ~/dentro.sh > kwin.log 2>&1; cat kwin.log | grep -vE "^kf|libinput" | tail -40; echo "--- plasmashell"; grep -iE "snowdesk|engine|Covered|main.qml|error" /tmp/shots/ps.log | head -40; ls -la /tmp/shots
