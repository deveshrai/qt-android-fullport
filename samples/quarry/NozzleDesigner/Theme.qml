// The app's colours and sizes, in one place.
pragma Singleton
import QtQuick
import NozzleDesigner

QtObject {
    readonly property color bg: "#0a101b"
    readonly property color panel: "#0f1726"
    readonly property color card: "#131d2e"
    readonly property color line: "#1f2b3f"
    readonly property color ink: "#e6edf6"
    readonly property color muted: "#8b97a8"
    readonly property color faint: "#5d6a7d"
    readonly property color accent: "#38bdf8"
    readonly property color accentInk: "#05203a"
    readonly property color slider: "#38bdf8"
    readonly property color warn: "#fbbf24"
    readonly property string mono: Designer.monoFont
    property real em: 16
}
