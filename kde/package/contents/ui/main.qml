import QtQuick
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import "engine" as Engine

WallpaperItem {
    id: root
    readonly property var c: root.configuration
    readonly property bool it: Qt.locale().name.startsWith("it")

    Engine.Snow {
        id: snow
        anchors.fill: parent
        // stesso ordine di Host::NPARAM (src/host.h)
        params: { const c = root.c; return [c.Snow, c.Wind, c.IconSnow ? 1 : 0, c.Hold, c.Pointer ? 1 : 0, c.Mount ? 1 : 0, c.Height, c.Lift ? 1 : 0, c.Tow ? 1 : 0, c.Ski ? 1 : 0, c.SkiFloor ? 1 : 0, c.SkiMount ? 1 : 0, c.SkiAmount, c.SkiFall ? 1 : 0, c.Cat ? 1 : 0, c.CatFloor ? 1 : 0, c.CatMount ? 1 : 0, c.CatMode, c.CatHi, c.CatLo, c.CatEvery]; }
        fps: root.c.Fps
        seed: root.c.Seed
        sky: root.c.Sky
        raise: root.c.Raise
        image: root.c.Image
        running: !(root.c.Pause && covered.item && covered.item.covered)
    }
    // Finestre a tutto schermo: lo sfondo si ferma. In un file a parte: se manca, si continua senza pausa.
    Loader { id: covered; anchors.fill: parent; source: "Covered.qml" }

    contextualActions: [
        PlasmaCore.Action { text: root.it ? "Fai passare il gatto delle nevi" : "Send out the snowcat"; icon.name: "weather-snow"; enabled: root.c.Cat; onTriggered: snow.cat() },
        PlasmaCore.Action { text: root.it ? "Togli la neve" : "Clear snow"; icon.name: "edit-clear"; onTriggered: snow.clear() }
    ]
}
