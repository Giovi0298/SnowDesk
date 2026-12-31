#!/bin/sh
# Installa o aggiorna SnowDesk per l'utente corrente, senza permessi di amministratore.
# Installs or updates SnowDesk for the current user, no admin rights needed.
set -e
cd "$(dirname "$0")"
command -v kpackagetool6 > /dev/null || { echo "Serve KDE Plasma 6 / KDE Plasma 6 is required"; exit 1; }
ID=io.github.giovi0298.snowdesk
if kpackagetool6 -t Plasma/Wallpaper -s "$ID" > /dev/null 2>&1; then
  kpackagetool6 -t Plasma/Wallpaper -u package
  echo "Aggiornato. Riavvia Plasma / Updated. Restart Plasma:  systemctl --user restart plasma-plasmashell"
else
  kpackagetool6 -t Plasma/Wallpaper -i package
  echo "Installato. Clic destro sul desktop > Configura desktop e sfondo > Tipo di sfondo: SnowDesk"
  echo "Installed. Right-click the desktop > Configure Desktop and Wallpaper > Wallpaper type: SnowDesk"
fi
