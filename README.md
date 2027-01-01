# ❄️ SnowDesk

**[Italiano](#italiano) · [English](#english)**

![SnowDesk](docs/preview.gif)

> 🤖 **Wallpaper vibecoded** – ideato da una persona e scritto interamente dall'IA (Claude), conversando.
> **Vibecoded wallpaper** – designed by a human and written entirely by AI (Claude), through conversation.

## ⬇️ Download

| | | Requisiti / Requirements |
|---|---|---|
| **Windows** | [SnowDesk.zip](https://github.com/Giovi0298/SnowDesk/releases/latest/download/SnowDesk.zip) | Windows 10/11, 64 bit |
| **Android** | [SnowDesk.apk](https://github.com/Giovi0298/SnowDesk/releases/latest/download/SnowDesk.apk) | Android 8.0+ |
| **Mac** ⚠️ *sperimentale / experimental* | [SnowDesk-Mac.zip](https://github.com/Giovi0298/SnowDesk/releases/latest/download/SnowDesk-Mac.zip) | macOS 11+, Intel e/and Apple Silicon |
| **Linux – KDE Plasma** | [SnowDesk-KDE.tar.gz](https://github.com/Giovi0298/SnowDesk/releases/latest/download/SnowDesk-KDE.tar.gz) | Plasma 6, x86_64 |
| **Linux – altri desktop / other desktops** | *in programma, senza una data / planned, no date yet* | GNOME, XFCE, Cinnamon… |
| **iPhone / iPad** | *non previsto / not planned* | [perché](#iphone-e-ipad) / [why](#iphone-and-ipad) |

[Tutte le versioni / All releases](https://github.com/Giovi0298/SnowDesk/releases)

## 📷 Foto e video / Photos and videos

| Montagne modellate dalle icone / Mountains shaped by icons | Seggiovia e gatto delle nevi / Chairlift and snowcat |
|---|---|
| ![Desktop](docs/desktop.jpg) | ![Seggiovia / Chairlift](docs/chairlift.jpg) |

| KDE Plasma 6 | Mac | Android |
|---|---|---|
| ![KDE Plasma](docs/kde.jpg) | ![Mac](docs/mac.jpg) | <img src="docs/android.jpg" width="220" alt="Android"> |

**Impostazioni / Settings**

![Impostazioni / Settings](docs/settings.png)

**Il cielo segue l'ora: un giorno in pochi secondi / The sky follows the time: a day in a few seconds**

![Cielo / Sky](docs/sky.gif)

**Sciatori colpiti dal mouse / Skiers hit by the mouse**

![Sciatori / Skiers](docs/skiers.gif)

**Video:** [▶️ montagne, seggiovie e icona spostata / mountains, chairlifts and a moved icon](docs/mountains.mp4) · [▶️ cadute e pendenze / tumbles and slopes](docs/skiers.mp4)

*Immagini generate dal motore di SnowDesk; i quadrati colorati sono icone di esempio. / Rendered by the SnowDesk engine; the coloured squares are sample icons.*

---

## Italiano

Sfondo animato per Windows: la neve si posa sulle icone, con sciatori, gatti delle nevi e montagne modellate dalle icone.

- **Neve** – si accumula sulle icone, seguendone la forma, e in fondo allo schermo. Trascini un'icona piano e la neve resta; di scatto e cade. Il mouse la sposta e la lancia.
- **Montagne** – si formano in base a dove sono le icone e cambiano quando le sposti.
- **Seggiovie e skilift** – le prime sui pendii più lunghi, i secondi sulle salite corte: portano su gli sciatori, che poi scendono in pista.
- **Gatti delle nevi** – partono quando la neve è alta e la riportano sotto la soglia. `Ctrl+Alt+G` per farli passare subito.
- **Sciatori di fondo** – seguono le pendenze. Se li colpisci col mouse cadono, poi si rialzano.
- **Cielo** – sempre notte, sempre giorno, oppure segue l'ora: alba, tramonto, sole e luna con la sua fase vera, calcolati senza internet da data, ora e fuso orario.

### Avvio

1. Scarica lo zip ed estrailo in una cartella.
2. Apri `SnowDesk.exe`. Non serve installare nulla.
3. Se compare "PC protetto da Windows": **Ulteriori informazioni → Esegui comunque**. Il programma non ha una firma digitale.

Per regolare tutto, clic sul fiocco di neve vicino all'orologio: si apre la finestra delle impostazioni. `SnowDesk.exe /gatto` fa partire il gatto anche da un collegamento.

### Android

1. Scarica `SnowDesk.apk` dal telefono e aprilo. Android chiede di consentire l'installazione dal browser: serve perché l'app non viene dal Play Store.
2. Apri SnowDesk e tocca **Imposta come sfondo**.
3. Per la neve sulle icone, attiva **Neve sulle icone** e segna le caselle occupate: Android non dice alle app dove sono le icone.

Scorri il dito per spostare la neve, tocca gli sciatori per farli cadere, doppio tocco per il gatto.

Con il cielo su **Segue l'ora** puoi attivare **Sole e luna come nel tuo cielo**: solo allora l'app chiede la posizione, e basta quella approssimativa. È l'unico permesso, è facoltativo, e senza si usa il fuso orario.

### Mac (sperimentale)

> ⚠️ **Nessuna persona ha ancora provato questa versione.** Chi cura il progetto non ha un Mac: l'app è stata verificata solo da prove automatiche su un Mac virtuale di GitHub (macOS 15, uno schermo), dove sfondo, icone, mouse, trascinamento e impostazioni funzionano. Su un Mac vero qualcosa potrebbe comportarsi diversamente. Se ne hai uno, [raccontaci com'è andata](https://github.com/Giovi0298/SnowDesk/issues/new/choose).

1. Estrai `SnowDesk-Mac.zip`, sposta SnowDesk in Applicazioni e aprilo.
2. macOS lo blocca, perché l'app non ha la firma a pagamento di Apple. Vai in **Impostazioni di Sistema → Privacy e sicurezza**, scendi fino a SnowDesk e scegli **Apri comunque**. Può succedere di nuovo a ogni nuova versione.
3. Quando chiede di controllare il **Finder**, consenti: serve solo a sapere dove sono le icone. Se rifiuti, tutto il resto funziona.

Impostazioni e uscita sono nel fiocco di neve in alto, nella barra dei menu. `Control+Opzione+G` fa partire il gatto.

### iPhone e iPad

SnowDesk non c'è e non è previsto. iOS non permette alle app di creare sfondi animati o interattivi e non dice dove sono le icone: resterebbe solo un'app da tenere aperta a schermo intero, cioè non uno sfondo. Inoltre, per distribuirla servirebbe un account sviluppatore Apple a pagamento.

### Linux: KDE Plasma 6

1. Estrai `SnowDesk-KDE.tar.gz` ed esegui `./install.sh` nella cartella (non servono permessi di amministratore).
2. Clic destro sul desktop → **Desktop e sfondo** → **Tipo di sfondo: SnowDesk**. Le impostazioni sono lì sotto.
3. Il gatto parte dal menu del clic destro sul desktop.

La neve si posa sulle icone, che devono essere visibili sul desktop (disposizione **Vista delle cartelle**), e segue quelle che trascini. Con altri processori, o se il plugin non si carica, si può compilare con `kde/build.sh`. Per aggiornare: `./install.sh`, poi `systemctl --user restart plasma-plasmashell`.

**Altri ambienti desktop:** l'intenzione è coprire anche GNOME, XFCE, Cinnamon e altri, ma non si sa quando saranno effettivamente pronti. Ognuno gestisce sfondo e icone a modo suo e va fatto a parte.

### Proposte

Dalle impostazioni, **Proponi un'idea** apre nel browser un modulo di GitHub già compilato: lo rileggi e lo invii tu, con il tuo account. Il programma non contiene chiavi né password e le proposte non toccano il codice: sono messaggi che l'autore legge e valuta.

### Privacy

Il programma non si collega a internet da solo: apre il browser soltanto quando premi un pulsante di GitHub. Legge posizione, nome e immagine delle icone del desktop solo per posarci la neve, senza salvarli. Le preferenze restano in `HKCU\Software\SnowDesk`.

Su Android la posizione, se la consenti, viene arrotondata a circa 10 km e salvata solo sul telefono, fuori dai backup. L'app non ha il permesso di usare internet, quindi non può inviarla. Si legge solo mentre le impostazioni sono aperte e si cancella quando spegni la voce.

---

## English

Live snow wallpaper for Windows: snow piles up on your desktop icons, with skiers, snowcats and mountains shaped by your icons.

- **Snow** – settles on your icons, following their outline, and along the bottom of the screen. Drag an icon slowly and the snow stays on; jerk it and the snow falls off. The mouse pushes and throws it.
- **Mountains** – take shape from where your icons are, and change as you move them.
- **Chairlifts and drag lifts** – the former on the longest slopes, the latter on short climbs: they take skiers up, who then ski back down.
- **Snowcats** – head out when the snow gets deep and bring it back down. Press `Ctrl+Alt+G` to send them right away.
- **Cross-country skiers** – follow the slopes. Hit them with the mouse and they tumble, then get back up.
- **Sky** – always night, always day, or following the time: sunrise, sunset, sun and moon with its real phase, worked out offline from date, time and time zone.

### Getting started

1. Download the zip and extract it to a folder.
2. Open `SnowDesk.exe`. There is nothing to install.
3. If "Windows protected your PC" appears: **More info → Run anyway**. The program is not digitally signed.

To adjust everything, click the snowflake near the clock to open the settings window. It is in Italian on Italian Windows and in English everywhere else. `SnowDesk.exe /gatto` sends out the snowcat from a shortcut.

### Android

1. Download `SnowDesk.apk` on your phone and open it. Android asks you to allow installs from the browser, because the app does not come from the Play Store.
2. Open SnowDesk and tap **Set as wallpaper**.
3. For snow on icons, turn on **Snow on icons** and mark the occupied cells: Android does not tell apps where icons are.

Swipe to move the snow, tap skiers to knock them over, double-tap for the snowcat.

With the sky set to **By time** you can turn on **Sun and moon as in your sky**: only then does the app ask for your location, and the approximate one is enough. It is the only permission, it is optional, and without it your time zone is used.

### Mac (experimental)

> ⚠️ **No person has tried this version yet.** The maintainer does not own a Mac: the app has only been checked by automated tests on a virtual Mac provided by GitHub (macOS 15, one display), where wallpaper, icons, mouse, dragging and settings work. Something may behave differently on a real Mac. If you have one, [tell us how it went](https://github.com/Giovi0298/SnowDesk/issues/new/choose).

1. Extract `SnowDesk-Mac.zip`, move SnowDesk to Applications and open it.
2. macOS blocks it, because the app does not have Apple's paid signature. Go to **System Settings → Privacy & Security**, scroll down to SnowDesk and choose **Open Anyway**. This may happen again with each new version.
3. When it asks to control **Finder**, allow it: this is only used to know where your icons are. If you decline, everything else still works.

Settings and quit are under the snowflake in the menu bar. `Control+Option+G` sends out the snowcat.

### iPhone and iPad

SnowDesk is not available there and is not planned. iOS does not let apps create animated or interactive wallpapers, and does not reveal where icons are: all that would be left is an app to keep open full screen, which is not a wallpaper. Distributing it would also require a paid Apple developer account.

### Linux: KDE Plasma 6

1. Extract `SnowDesk-KDE.tar.gz` and run `./install.sh` in the folder (no admin rights needed).
2. Right-click the desktop → **Desktop and Wallpaper** → **Wallpaper type: SnowDesk**. The settings are right below.
3. Send out the snowcat from the desktop's right-click menu.

Snow settles on your icons, which must be shown on the desktop (**Folder View** layout), and follows the ones you drag. On other processors, or if the plugin does not load, build it with `kde/build.sh`. To update: `./install.sh`, then `systemctl --user restart plasma-plasmashell`.

**Other desktop environments:** the plan is to cover GNOME, XFCE, Cinnamon and others too, but there is no telling when they will actually be ready. Each one handles wallpaper and icons in its own way and needs separate work.

### Suggestions

In the settings, **Suggest an idea** opens a pre-filled GitHub form in your browser: you check it and send it with your own account. The program contains no keys or passwords, and suggestions cannot touch the code: they are messages for the author to read and consider.

### Privacy

The program never connects to the internet by itself: it only opens your browser when you press a GitHub button. It reads the position, name and image of your desktop icons only to place snow on them, and does not save them. Preferences are kept in `HKCU\Software\SnowDesk`.

On Android your location, if you allow it, is rounded to about 10 km and saved only on the phone, outside backups. The app has no internet permission, so it cannot send it. It is read only while the settings are open and deleted when you turn the option off.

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
| `src/cielo.h` | ora del giorno, sole e luna / time of day, sun and moon |
| `src/gatto.h` | disegno del gatto delle nevi / snowcat artwork |
| `src/main.cpp` | desktop di Windows e icone / Windows desktop and icons |
| `src/host.h` | parte comune ad Android, KDE e Mac / shared by Android, KDE and Mac |
| `android/` | app Android / Android app |
| `mac/` | app per Mac / Mac app |
| `kde/` | sfondo per KDE Plasma 6 / KDE Plasma 6 wallpaper |
| `src/settings.h` | finestra delle impostazioni e proposte / settings window and suggestions |

Ogni nuovo numero in `VERSION` pubblica una release in automatico. / Each new number in `VERSION` publishes a release automatically.

## Licenza / License

[MIT](LICENSE)
