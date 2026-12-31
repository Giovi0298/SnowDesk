# ❄️ SnowDesk

**[Italiano](#italiano) · [English](#english)**

![SnowDesk](docs/preview.gif)

> 🤖 **Wallpaper vibecoded** – ideato da una persona e scritto interamente dall'IA (Claude), conversando.
> **Vibecoded wallpaper** – designed by a human and written entirely by AI (Claude), through conversation.

### [⬇️ Download SnowDesk.zip](https://github.com/Giovi0298/SnowDesk/releases/latest/download/SnowDesk.zip)

Windows 10/11 · 64 bit · [tutte le versioni / all releases](https://github.com/Giovi0298/SnowDesk/releases)

## 📷 Foto e video / Photos and videos

| Montagne modellate dalle icone / Mountains shaped by icons | Gatto delle nevi e sciatori / Snowcat and skiers |
|---|---|
| ![Desktop](docs/desktop.jpg) | ![Gatto delle nevi / Snowcat](docs/snowcat.jpg) |

**Sciatori colpiti dal mouse / Skiers hit by the mouse**

![Sciatori / Skiers](docs/skiers.gif)

**Video:** [▶️ montagne, gatti e icona spostata / mountains, snowcats and a moved icon](docs/mountains.mp4) · [▶️ cadute e pendenze / tumbles and slopes](docs/skiers.mp4)

*Immagini generate dal motore di SnowDesk; i quadrati colorati sono icone di esempio. / Rendered by the SnowDesk engine; the coloured squares are sample icons.*

---

## Italiano

Sfondo animato per Windows: la neve si posa sulle icone, con sciatori, gatti delle nevi e montagne modellate dalle icone.

- **Neve** – si accumula sulle icone, seguendone la forma, e in fondo allo schermo. Trascini un'icona piano e la neve resta; di scatto e cade. Il mouse la sposta e la lancia.
- **Montagne** – si formano in base a dove sono le icone e cambiano quando le sposti.
- **Gatti delle nevi** – partono quando la neve è alta e la riportano sotto la soglia. `Ctrl+Alt+G` per farli passare subito.
- **Sciatori di fondo** – seguono le pendenze. Se li colpisci col mouse cadono, poi si rialzano.

### Avvio

1. Scarica lo zip ed estrailo in una cartella.
2. Apri `SnowDesk.exe`. Non serve installare nulla.
3. Se compare "PC protetto da Windows": **Ulteriori informazioni → Esegui comunque**. Il programma non ha una firma digitale.

Tutte le opzioni sono nel menu del fiocco di neve vicino all'orologio. `SnowDesk.exe /gatto` fa partire il gatto anche da un collegamento.

### Privacy

Il programma non si collega a internet. Legge posizione, nome e immagine delle icone del desktop solo per posarci la neve, senza salvarli. Le preferenze restano in `HKCU\Software\SnowDesk`.

---

## English

Live snow wallpaper for Windows: snow piles up on your desktop icons, with skiers, snowcats and mountains shaped by your icons.

- **Snow** – settles on your icons, following their outline, and along the bottom of the screen. Drag an icon slowly and the snow stays on; jerk it and the snow falls off. The mouse pushes and throws it.
- **Mountains** – take shape from where your icons are, and change as you move them.
- **Snowcats** – head out when the snow gets deep and bring it back down. Press `Ctrl+Alt+G` to send them right away.
- **Cross-country skiers** – follow the slopes. Hit them with the mouse and they tumble, then get back up.

### Getting started

1. Download the zip and extract it to a folder.
2. Open `SnowDesk.exe`. There is nothing to install.
3. If "Windows protected your PC" appears: **More info → Run anyway**. The program is not digitally signed.

All options are in the menu of the snowflake icon near the clock. The menu is in Italian on Italian Windows and in English everywhere else. `SnowDesk.exe /gatto` sends out the snowcat from a shortcut.

### Privacy

The program never connects to the internet. It reads the position, name and image of your desktop icons only to place snow on them, and does not save them. Preferences are kept in `HKCU\Software\SnowDesk`.

---

## Compilare / Building

```sh
pip install ziglang==0.17.1
./build.sh        # Linux, macOS
build.bat         # Windows
./test/run.sh     # prove del motore / engine tests (g++)
```

| File | |
|---|---|
| `src/sim.h` | simulazione e disegno, indipendenti da Windows / simulation and drawing, platform-independent |
| `src/gatto.h` | disegno del gatto delle nevi / snowcat artwork |
| `src/main.cpp` | desktop di Windows, icone, menu / Windows desktop, icons, menu |

Ogni nuovo numero in `VERSION` pubblica una release in automatico. / Each new number in `VERSION` publishes a release automatically.

## Licenza / License

[MIT](LICENSE)
