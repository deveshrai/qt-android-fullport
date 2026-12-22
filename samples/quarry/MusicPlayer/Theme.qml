// The app's colours and sizes, in one place: dark, as the original.
pragma Singleton
import QtQuick

QtObject {
    readonly property color bg: "#0d0e12"
    readonly property color panel: "#121318"
    readonly property color card: "#1a1c23"
    readonly property color raised: "#23252e"
    readonly property color line: "#262833"
    readonly property color ink: "#f1f2f5"
    readonly property color muted: "#9ca0ad"
    readonly property color faint: "#6b7080"
    readonly property color accent: "#f43f5e"
    property real em: 16
}
