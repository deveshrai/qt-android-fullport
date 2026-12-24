// The dashboard: a watchlist with live prices (a sidebar, or a strip along the top on a phone),
// a search, the chart with its range, the day's numbers, the company and the history.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Stocks

ApplicationWindow {
    id: window
    width: 1280
    height: 820
    visible: true
    title: qsTr("Stock Dashboard")
    color: "#0e121a"
    palette.window: "#0e121a"
    palette.windowText: "#e2e8f0"
    palette.base: "#161b26"
    palette.alternateBase: "#1b2130"
    palette.text: "#e2e8f0"
    palette.button: "#1e2635"
    palette.buttonText: "#e2e8f0"
    palette.highlight: "#3b82f6"
    palette.highlightedText: "white"
    palette.placeholderText: "#64748b"
    palette.mid: "#2b3445"
    palette.midlight: "#334155"
    palette.dark: "#3b82f6"
    palette.light: "#475569"
    palette.shadow: "black"
    palette.toolTipBase: "#1e2635"
    palette.toolTipText: "#e2e8f0"
    palette.brightText: "white"
    palette.link: "#60a5fa"

    property string startTicker: "AAPL"
    FontMetrics { id: fm }
    readonly property real em: fm.height
    readonly property bool wide: width >= 42 * em // an unfolded Fold or a tablet: ~49 em on Android

    readonly property var watchlist: [
        { symbol: "AAPL", name: "Apple" }, { symbol: "MSFT", name: "Microsoft" }, { symbol: "NVDA", name: "NVIDIA" },
        { symbol: "GOOGL", name: "Alphabet" }, { symbol: "AMZN", name: "Amazon" }, { symbol: "META", name: "Meta" },
        { symbol: "TSLA", name: "Tesla" }, { symbol: "^GSPC", name: "S&P 500" }]
    property var quotes: ({})
    property string ticker: ""
    property int range: 3
    property var data: null
    property string message: ""
    readonly property var q: data ? data.quote : null
    readonly property var company: data ? data.company : ({})
    readonly property bool up: !q || q.change >= 0

    function show(t) {
        const n = stocks.normalize(t)
        if (!n) { message = qsTr("“%1” isn't a ticker.").arg(t); return }
        ticker = n
        message = qsTr("Looking up %1…").arg(n)
        stocks.load(n, range)
    }
    function num(v, d) { return v === undefined || v === null || isNaN(v) ? "–" : Number(v).toLocaleString(Qt.locale("en_US"), "f", d === undefined ? 2 : d) }
    function vol(v) { return v >= 1e9 ? (v / 1e9).toFixed(2) + " B" : v >= 1e6 ? (v / 1e6).toFixed(2) + " M" : v >= 1e3 ? (v / 1e3).toFixed(1) + " K" : num(v, 0) }

    StockData {
        id: stocks
        onLoaded: d => { window.data = d; window.message = "" }
        onFailed: (t, m) => window.message = m
        onQuoted: (t, quote) => { const all = Object.assign({}, window.quotes); all[t] = quote; window.quotes = all }
    }
    StockData { id: watcher; onQuoted: (t, quote) => stocks.quoted(t, quote) }
    function refreshWatchlist() { for (const w of watchlist) watcher.quote(w.symbol) }
    Timer { interval: 60000; repeat: true; running: true; onTriggered: window.refreshWatchlist() }
    Component.onCompleted: { refreshWatchlist(); show(startTicker) }

    component Watchlist: ListView {
        clip: true
        spacing: 0.15 * window.em
        model: window.watchlist
        delegate: WatchRow {
            required property var modelData
            width: ListView.view.width
            em: window.em
            symbol: modelData.symbol
            name: modelData.name
            quote: window.quotes[modelData.symbol] || null
            selected: window.ticker === modelData.symbol
            onClicked: window.show(modelData.symbol)
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Sidebar (wide).
        Rectangle {
            visible: window.wide
            Layout.fillHeight: true
            Layout.preferredWidth: 16 * window.em
            color: "#121722"
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 0.8 * window.em
                spacing: 0.6 * window.em
                Text { text: qsTr("Watchlist"); color: "white"; font.bold: true; font.pixelSize: window.em * 1.2 }
                Watchlist { Layout.fillWidth: true; Layout.fillHeight: true }
            }
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: main.implicitHeight + 2 * window.em
            clip: true
            ScrollBar.vertical: ScrollBar {}

            ColumnLayout {
                id: main
                x: window.em; y: window.em
                width: parent.width - 2 * window.em
                spacing: 0.8 * window.em

                // Search and range.
                GridLayout {
                    Layout.fillWidth: true
                    columns: window.wide ? 3 : 2
                    TextField {
                        id: search
                        Layout.fillWidth: true
                        placeholderText: qsTr("Search a ticker: AMD, ^DJI…")
                        inputMethodHints: Qt.ImhPreferUppercase | Qt.ImhNoPredictiveText
                        onAccepted: { window.show(text); text = "" }
                    }
                    Button { text: qsTr("Go"); onClicked: search.accepted() }
                    Row {
                        Layout.columnSpan: window.wide ? 1 : 2
                        spacing: 0.2 * window.em
                        Repeater {
                            model: ["1M", "3M", "6M", "1Y", "5Y"]
                            Rectangle {
                                required property string modelData
                                required property int index
                                width: 3 * window.em; height: 2 * window.em; radius: height / 2
                                color: window.range === index ? "#3b82f6" : "#1e2635"
                                Text { anchors.centerIn: parent; text: modelData; color: "white"; font.bold: window.range === index }
                                TapHandler { onTapped: { window.range = index; if (window.ticker) stocks.load(window.ticker, index) } }
                            }
                        }
                    }
                }

                // A strip of the watchlist (phone).
                ListView {
                    visible: !window.wide
                    Layout.fillWidth: true
                    Layout.preferredHeight: 2.2 * window.em
                    orientation: ListView.Horizontal
                    spacing: 0.3 * window.em
                    clip: true
                    model: window.watchlist
                    delegate: Rectangle {
                        required property var modelData
                        readonly property var quote: window.quotes[modelData.symbol]
                        width: chipText.implicitWidth + window.em; height: 2.2 * window.em; radius: height / 2
                        color: window.ticker === modelData.symbol ? "#1e3a8a" : "#1e2635"
                        Text {
                            id: chipText
                            anchors.centerIn: parent
                            textFormat: Text.StyledText
                            color: "#e2e8f0"
                            text: "<b>" + modelData.symbol.replace("^", "") + "</b>" + (parent.quote ? " <font color='" + (parent.quote.change >= 0 ? "#22c55e" : "#ef4444") + "'>"
                                  + (parent.quote.change >= 0 ? "+" : "−") + Math.abs(parent.quote.changePercent).toFixed(1) + "%</font>" : "")
                        }
                        TapHandler { onTapped: window.show(modelData.symbol) }
                    }
                }

                Text { visible: window.message !== ""; text: window.message; color: "#94a3b8"; wrapMode: Text.Wrap; Layout.fillWidth: true }

                // The quote.
                ColumnLayout {
                    visible: window.q !== null
                    spacing: 0.1 * window.em
                    Text { text: window.q ? window.q.name : ""; color: "white"; font.pixelSize: window.em * 1.4; font.bold: true; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    Text { text: window.q ? [window.q.symbol, window.q.exchange, window.q.currency].join(" · ") : ""; color: "#94a3b8" }
                    RowLayout {
                        Text { text: window.q ? window.num(window.q.price) : ""; color: "white"; font.pixelSize: window.em * 2.2; font.weight: Font.DemiBold }
                        Rectangle {
                            radius: 0.4 * window.em
                            color: window.up ? "#14532d" : "#7f1d1d"
                            implicitWidth: changeText.implicitWidth + window.em
                            implicitHeight: changeText.implicitHeight + 0.4 * window.em
                            Text { id: changeText; anchors.centerIn: parent; color: window.up ? "#4ade80" : "#fca5a5"; font.bold: true
                                   text: window.q ? (window.up ? "+" : "−") + window.num(Math.abs(window.q.change)) + " (" + window.num(Math.abs(window.q.changePercent)) + "%)" : "" }
                        }
                    }
                }

                GridLayout {
                    visible: window.data !== null
                    Layout.fillWidth: true
                    columns: window.width >= 64 * window.em ? 2 : 1
                    columnSpacing: 0.8 * window.em
                    rowSpacing: 0.8 * window.em

                    Card {
                        em: window.em
                        title: qsTr("CLOSING PRICE")
                        Layout.fillWidth: true
                        Layout.preferredWidth: 3
                        Layout.alignment: Qt.AlignTop
                        PriceChart { Layout.fillWidth: true; Layout.preferredHeight: 15 * window.em; em: window.em; bars: window.data ? window.data.bars : [] }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 2
                        Layout.alignment: Qt.AlignTop
                        spacing: 0.8 * window.em
                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 0.5 * window.em
                            rowSpacing: 0.5 * window.em
                            StatTile { em: window.em; Layout.fillWidth: true; label: qsTr("Open"); value: window.q ? window.num(window.q.open) : "" }
                            StatTile { em: window.em; Layout.fillWidth: true; label: qsTr("Previous close"); value: window.q ? window.num(window.q.previousClose) : "" }
                            StatTile { em: window.em; Layout.fillWidth: true; label: qsTr("Day range"); value: window.q ? window.num(window.q.dayLow) + " – " + window.num(window.q.dayHigh) : "" }
                            StatTile { em: window.em; Layout.fillWidth: true; label: qsTr("52-week range"); value: window.q ? window.num(window.q.yearLow) + " – " + window.num(window.q.yearHigh) : "" }
                            StatTile { em: window.em; Layout.fillWidth: true; label: qsTr("Volume"); value: window.q ? window.vol(window.q.volume) : "" }
                            StatTile { em: window.em; Layout.fillWidth: true; label: qsTr("Sector"); value: window.company.sector || "–" }
                        }
                        Card {
                            em: window.em
                            title: qsTr("COMPANY")
                            Layout.fillWidth: true
                            Repeater {
                                model: [[qsTr("Industry"), window.company.industry], [qsTr("Registered as"), window.company.secName],
                                        [qsTr("Address"), window.company.address], [qsTr("Incorporated in"), window.company.incorporated],
                                        [qsTr("Annual report"), window.company.reportForm ? window.company.reportForm + ", " + window.company.reportDate : ""]]
                                RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Text { text: modelData[0]; color: "#64748b"; Layout.preferredWidth: 8 * window.em; Layout.alignment: Qt.AlignTop }
                                    Text { text: modelData[1] || "–"; color: "#e2e8f0"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                                }
                            }
                            Flow {
                                Layout.fillWidth: true
                                Layout.topMargin: 0.4 * window.em
                                spacing: 0.4 * window.em
                                Repeater {
                                    model: [[qsTr("Yahoo Finance"), "yahoo"], [qsTr("SEC filings"), "sec"], [qsTr("Annual report"), "report"], [qsTr("Website"), "website"]]
                                    Button {
                                        required property var modelData
                                        readonly property string url: window.data ? window.data.links[modelData[1]] : ""
                                        text: modelData[0]
                                        enabled: url !== ""
                                        opacity: enabled ? 1 : 0.5
                                        onClicked: Qt.openUrlExternally(url)
                                    }
                                }
                            }
                        }
                    }
                }

                Card {
                    visible: window.data !== null
                    em: window.em
                    title: window.range === 4 ? qsTr("WEEKLY HISTORY") : qsTr("DAILY HISTORY")
                    Layout.fillWidth: true
                    RowLayout {
                        Layout.fillWidth: true
                        Repeater {
                            model: [qsTr("Date"), qsTr("Open"), qsTr("High"), qsTr("Low"), qsTr("Close"), qsTr("Volume")]
                            Text { required property string modelData; required property int index
                                   visible: window.wide || (index !== 2 && index !== 3)
                                   text: modelData; color: "#64748b"; Layout.fillWidth: true; Layout.preferredWidth: 1
                                   horizontalAlignment: index ? Text.AlignRight : Text.AlignLeft }
                        }
                    }
                    ListView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 12 * 1.6 * window.em
                        clip: true
                        model: window.data ? window.data.bars.slice().reverse() : []
                        delegate: RowLayout {
                            required property var modelData
                            width: ListView.view.width
                            height: 1.6 * window.em
                            Repeater {
                                model: [Qt.formatDate(new Date(modelData.time), "d MMM yyyy"), window.num(modelData.open), window.num(modelData.high),
                                        window.num(modelData.low), window.num(modelData.close), window.vol(modelData.volume)]
                                Text { required property string modelData; required property int index
                                       visible: window.wide || (index !== 2 && index !== 3)
                                       text: modelData; color: index === 4 ? "white" : "#cbd5e1"; Layout.fillWidth: true; Layout.preferredWidth: 1
                                       horizontalAlignment: index ? Text.AlignRight : Text.AlignLeft }
                            }
                        }
                    }
                }
            }
        }
    }
}
