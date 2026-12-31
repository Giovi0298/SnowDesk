#!/bin/bash
# Avvia un vero Plasma 6 su uno schermo virtuale, installa SnowDesk, lo imposta e fotografa il desktop.
cd ~; export XDG_RUNTIME_DIR=/tmp/run-prova LANG=C.UTF-8 QT_QUICK_BACKEND=software KWIN_COMPOSE=Q LIBGL_ALWAYS_SOFTWARE=1 SNOWDESK_DEBUG=1 QT_FORCE_STDERR_LOGGING=1 QT_ASSUME_STDERR_HAS_CONSOLE=1 XDG_CURRENT_DESKTOP=KDE KDE_FULL_SESSION=true KDE_SESSION_VERSION=6 XDG_SESSION_TYPE=wayland; mkdir -p $XDG_RUNTIME_DIR ~/Desktop; chmod 700 $XDG_RUNTIME_DIR
tar xzf SnowDesk-KDE.tar.gz; for i in 1 2 3; do echo "prova $i" > ~/Desktop/nota$i.txt; done; mkdir -p ~/Desktop/cartella; printf '[Desktop Entry]\nType=Link\nName=Web\nIcon=internet-web-browser\nURL=https://kde.org\n' > ~/Desktop/web.desktop
cat > dentro.sh <<'S'
cd ~/SnowDesk-KDE && ./install.sh; kpackagetool6 -t Plasma/Wallpaper -l 2>/dev/null | grep -i snow
kbuildsycoca6 > /dev/null 2>&1; plasmashell --no-respawn > /tmp/shots/ps.log 2>&1 & sleep 25
Q=$(command -v qdbus6 || echo /usr/lib/qt6/bin/qdbus)
$Q org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript 'desktops().forEach(d => { d.wallpaperPlugin = "io.github.giovi0298.snowdesk"; d.currentConfigGroup = ["Wallpaper", "io.github.giovi0298.snowdesk", "General"]; d.writeConfig("Snow", 280); d.writeConfig("SkiAmount", 2); d.reloadConfig(); print(d.wallpaperPlugin + " " + d.type); });'
sleep 48; ps -C plasmashell -o pcpu,rss,etime
konsole --fullscreen > /dev/null 2>&1 & sleep 26; pkill konsole; sleep 2; pgrep plasmashell > /dev/null && echo PLASMA-VIVO
S
chmod +x dentro.sh
cat > fuori.sh <<'S'
kwin_wayland --virtual --width 1600 --height 900 --no-lockscreen --socket wayland-prova > ~/kwin.log 2>&1 & K=$!
sleep 6; kill -0 $K || echo "kwin uscito"; ls $XDG_RUNTIME_DIR; export WAYLAND_DISPLAY=wayland-prova QT_QPA_PLATFORM=wayland; dbus-update-activation-environment --all 2>/dev/null; ./dentro.sh; kill $K
S
timeout -k 3 200 dbus-run-session -- bash fuori.sh > fuori.log 2>&1 < /dev/null; grep -v dbus-daemon fuori.log | tail -30; echo "--- kwin"; tail -15 kwin.log; echo "--- plasmashell"; grep -vE "udisks2|qsqlquery" /tmp/shots/ps.log | tail -40; ls -la /tmp/shots
