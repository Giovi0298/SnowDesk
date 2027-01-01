import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// Plasma non fa scorrere le impostazioni degli sfondi piu' alte della finestra: lo scorrimento sta qui.
Item {
    id: form
    implicitHeight: Kirigami.Units.gridUnit * 14
    implicitWidth: layout.implicitWidth
    property var parentLayout
    property var configDialog
    property var wallpaperConfiguration
    property alias cfg_Snow: fSnow.value
    property alias cfg_Wind: fWind.value
    property alias cfg_IconSnow: fIconSnow.checked
    property alias cfg_Hold: fHold.value
    property alias cfg_Pointer: fPointer.checked
    property alias cfg_Mount: fMount.checked
    property alias cfg_Height: fHeight.value
    property alias cfg_Lift: fLift.checked
    property alias cfg_Tow: fTow.checked
    property alias cfg_Ski: fSki.checked
    property alias cfg_SkiFloor: fSkiFloor.checked
    property alias cfg_SkiMount: fSkiMount.checked
    property alias cfg_SkiAmount: fSkiAmount.currentIndex
    property alias cfg_SkiFall: fSkiFall.checked
    property alias cfg_Cat: fCat.checked
    property alias cfg_CatFloor: fCatFloor.checked
    property alias cfg_CatMount: fCatMount.checked
    property alias cfg_CatMode: fCatMode.currentIndex
    property alias cfg_CatHi: fCatHi.value
    property alias cfg_CatLo: fCatLo.value
    property alias cfg_CatEvery: fCatEvery.value
    property alias cfg_Raise: fRaise.value
    property alias cfg_Pause: fPause.checked
    property alias cfg_Image: fImage.text
    property alias cfg_Sky: fSky.currentIndex
    property int cfg_Fps: 30
    property int cfg_Seed: 7
    function t(it, en) { return Qt.locale().name.startsWith("it") ? it : en; }

    QQC2.ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth
        QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

        Kirigami.FormLayout {
            id: layout
            width: scroll.availableWidth
            twinFormLayouts: form.parentLayout ? [form.parentLayout] : []

            Kirigami.Separator { Kirigami.FormData.isSection: true; Kirigami.FormData.label: t("Neve", "Snow") }
            RowLayout { Kirigami.FormData.label: t("Nevicata:", "Snowfall:")
                QQC2.Slider { id: fSnow; from: 0; to: 300; stepSize: 5; snapMode: QQC2.Slider.SnapAlways; Layout.preferredWidth: Kirigami.Units.gridUnit * 14 }
                QQC2.Label { readonly property int value: Math.round(fSnow.value); text: value + "%" }
            }
            RowLayout { Kirigami.FormData.label: t("Vento:", "Wind:"); enabled: fSnow.value > 0
                QQC2.Slider { id: fWind; from: 0; to: 300; stepSize: 10; snapMode: QQC2.Slider.SnapAlways; Layout.preferredWidth: Kirigami.Units.gridUnit * 14 }
                QQC2.Label { readonly property int value: Math.round(fWind.value); text: value + "%" }
            }
            QQC2.CheckBox { id: fIconSnow; text: t("Neve sulle icone", "Snow on icons") }
            RowLayout { Kirigami.FormData.label: t("Tenuta quando trascini:", "Grip while dragging:"); enabled: fIconSnow.checked
                QQC2.Slider { id: fHold; from: 40; to: 300; stepSize: 10; snapMode: QQC2.Slider.SnapAlways; Layout.preferredWidth: Kirigami.Units.gridUnit * 14 }
                QQC2.Label { readonly property int value: Math.round(fHold.value); text: value + "%" }
            }
            QQC2.CheckBox { id: fPointer; text: t("Il mouse sposta la neve", "Mouse moves the snow") }
            Kirigami.Separator { Kirigami.FormData.isSection: true; Kirigami.FormData.label: t("Montagne", "Mountains") }
            QQC2.CheckBox { id: fMount; text: t("Montagne sotto le icone", "Mountains below the icons") }
            RowLayout { Kirigami.FormData.label: t("Altezza:", "Height:"); enabled: fMount.checked
                QQC2.Slider { id: fHeight; from: 50; to: 140; stepSize: 5; snapMode: QQC2.Slider.SnapAlways; Layout.preferredWidth: Kirigami.Units.gridUnit * 14 }
                QQC2.Label { readonly property int value: Math.round(fHeight.value); text: value + "%" }
            }
            QQC2.CheckBox { id: fLift; text: t("Seggiovie sui pendii lunghi", "Chairlifts on long slopes"); enabled: fMount.checked }
            QQC2.CheckBox { id: fTow; text: t("Skilift sulle salite corte", "Drag lifts on short climbs"); enabled: fMount.checked }
            Kirigami.Separator { Kirigami.FormData.isSection: true; Kirigami.FormData.label: t("Sciatori", "Skiers") }
            QQC2.CheckBox { id: fSki; text: t("Sciatori di fondo", "Cross-country skiers") }
            QQC2.CheckBox { id: fSkiFloor; text: t("Sulla base", "Along the bottom"); enabled: fSki.checked }
            QQC2.CheckBox { id: fSkiMount; text: t("Sulle montagne", "On the mountains"); enabled: fSki.checked && fMount.checked }
            QQC2.ComboBox { id: fSkiAmount; Kirigami.FormData.label: t("Quanti:", "How many:"); model: [t("Pochi", "Few"), t("Normali", "Normal"), t("Tanti", "Many")]; enabled: fSki.checked }
            QQC2.CheckBox { id: fSkiFall; text: t("Cadono se li colpisci col mouse", "Fall when hit with the mouse"); enabled: fSki.checked }
            Kirigami.Separator { Kirigami.FormData.isSection: true; Kirigami.FormData.label: t("Gatto delle nevi", "Snowcat") }
            QQC2.CheckBox { id: fCat; text: t("Gatto delle nevi", "Snowcat") }
            QQC2.CheckBox { id: fCatFloor; text: t("Sulla base", "Along the bottom"); enabled: fCat.checked }
            QQC2.CheckBox { id: fCatMount; text: t("Sulle montagne", "On the mountains"); enabled: fCat.checked && fMount.checked }
            QQC2.ComboBox { id: fCatMode; Kirigami.FormData.label: t("Quando passa:", "When it runs:"); model: [t("Con la neve alta", "When snow is deep"), t("A intervalli", "At intervals"), t("Solo a comando", "On demand only")]; enabled: fCat.checked }
            RowLayout { Kirigami.FormData.label: t("Parte sopra:", "Starts above:"); enabled: fCat.checked && fCatMode.currentIndex === 0
                QQC2.Slider { id: fCatHi; from: 8; to: 80; stepSize: 1; snapMode: QQC2.Slider.SnapAlways; Layout.preferredWidth: Kirigami.Units.gridUnit * 14 }
                QQC2.Label { readonly property int value: Math.round(fCatHi.value); text: value + " px" }
            }
            RowLayout { Kirigami.FormData.label: t("Si ferma sotto:", "Stops below:"); enabled: fCat.checked && fCatMode.currentIndex === 0
                QQC2.Slider { id: fCatLo; from: 2; to: 60; stepSize: 1; snapMode: QQC2.Slider.SnapAlways; Layout.preferredWidth: Kirigami.Units.gridUnit * 14 }
                QQC2.Label { readonly property int value: Math.round(fCatLo.value); text: value + " px" }
            }
            RowLayout { Kirigami.FormData.label: t("Pausa fra i passaggi:", "Pause between runs:"); enabled: fCat.checked && fCatMode.currentIndex === 1
                QQC2.Slider { id: fCatEvery; from: 10; to: 600; stepSize: 10; snapMode: QQC2.Slider.SnapAlways; Layout.preferredWidth: Kirigami.Units.gridUnit * 14 }
                QQC2.Label { readonly property int value: Math.round(fCatEvery.value); text: value < 60 ? value + " s" : Math.floor(value / 60) + " min" + (value % 60 ? " " + value % 60 + " s" : "") }
            }
            QQC2.Label { text: t("Per farlo partire: clic destro sul desktop.", "To send it out: right-click the desktop."); opacity: 0.7; font: Kirigami.Theme.smallFont }
            Kirigami.Separator { Kirigami.FormData.isSection: true; Kirigami.FormData.label: t("Sfondo", "Background") }
            RowLayout { Kirigami.FormData.label: t("Immagine:", "Picture:")
                QQC2.TextField { id: fImage; placeholderText: t("Paesaggio invernale", "Winter scenery"); Layout.preferredWidth: Kirigami.Units.gridUnit * 14 }
                QQC2.Button { icon.name: "document-open"; text: t("Scegli…", "Choose…"); onClicked: dialog.open() }
                QQC2.Button { icon.name: "edit-clear"; enabled: fImage.text.length > 0; onClicked: fImage.text = ""; QQC2.ToolTip.text: t("Torna al paesaggio", "Back to the scenery"); QQC2.ToolTip.visible: hovered; Accessible.name: QQC2.ToolTip.text }
            }
            QQC2.ComboBox { id: fSky; Kirigami.FormData.label: t("Cielo:", "Sky:"); model: [t("Notte", "Night"), t("Giorno", "Day"), t("Segue l'ora", "Follows the time")]; enabled: fImage.text.length === 0 }
            QQC2.Button { text: t("Nuovo paesaggio", "New scenery"); enabled: fImage.text.length === 0; onClicked: form.cfg_Seed = Math.floor(Math.random() * 2147483647) }
            RowLayout { Kirigami.FormData.label: t("Alza la base:", "Raise the ground:")
                QQC2.Slider { id: fRaise; from: 0; to: 200; stepSize: 5; snapMode: QQC2.Slider.SnapAlways; Layout.preferredWidth: Kirigami.Units.gridUnit * 14 }
                QQC2.Label { readonly property int value: Math.round(fRaise.value); text: value / 10 + "%" }
            }
            QQC2.ComboBox { id: fFpsBox; currentIndex: form.cfg_Fps <= 20 ? 0 : form.cfg_Fps >= 60 ? 2 : 1; onActivated: i => form.cfg_Fps = [20, 30, 60][i]; Kirigami.FormData.label: t("Fluidità:", "Smoothness:"); model: [t("20 fps", "20 fps"), t("30 fps", "30 fps"), t("60 fps", "60 fps")] }
            QQC2.CheckBox { id: fPause; text: t("Fermati quando una finestra copre lo schermo", "Stop when a window covers the screen") }
            Kirigami.Separator { Kirigami.FormData.isSection: true }
            QQC2.Button { icon.name: "globe"; text: t("Proponi un'idea su GitHub", "Suggest an idea on GitHub"); onClicked: Qt.openUrlExternally("https://github.com/Giovi0298/SnowDesk/issues/new?template=idea.yml&versione=@VERSION@%20KDE") }

            // la soglia bassa resta sempre sotto quella alta
            Connections { target: fCatHi; function onMoved() { if (fCatLo.value > fCatHi.value - 3) fCatLo.value = fCatHi.value - 3; } }
            Connections { target: fCatLo; function onMoved() { if (fCatHi.value < fCatLo.value + 3) fCatHi.value = fCatLo.value + 3; } }
            FileDialog { id: dialog; nameFilters: [t("Immagini", "Images") + " (*.jpg *.jpeg *.png *.webp)"]; onAccepted: fImage.text = selectedFile }
        }
    }
}
