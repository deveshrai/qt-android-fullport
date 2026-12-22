// The menu and what options do to it: recipes as layers, colours, price and summary.
pragma Singleton
import QtQuick

QtObject {
    readonly property var menu: [
        { name: "Espresso",   note: "short and intense",           price: 2.20, layers: [["espresso", 0.28], ["crema", 0.06]] },
        { name: "Doppio",     note: "a double shot",               price: 2.80, layers: [["espresso", 0.46], ["crema", 0.07]] },
        { name: "Americano",  note: "espresso, hot water",         price: 2.90, layers: [["water", 0.78], ["crema", 0.05]] },
        { name: "Cappuccino", note: "espresso, milk, foam",        price: 3.40, layers: [["espresso", 0.28], ["milk", 0.30], ["foam", 0.30]] },
        { name: "Latte",      note: "lots of milk",                price: 3.60, layers: [["espresso", 0.22], ["milk", 0.56], ["foam", 0.12]] },
        { name: "Flat White", note: "velvety microfoam",           price: 3.50, layers: [["espresso", 0.32], ["milk", 0.44], ["foam", 0.07]] },
        { name: "Macchiato",  note: "espresso, a cap of foam",     price: 2.70, layers: [["espresso", 0.32], ["foam", 0.16]] },
        { name: "Mocha",      note: "chocolate, espresso, cream",  price: 3.90, layers: [["chocolate", 0.16], ["espresso", 0.24], ["milk", 0.32], ["cream", 0.16]] }
    ]
    readonly property var sizes: ["Small", "Medium", "Large"]
    readonly property var milks: ["Whole", "Oat", "Almond", "Skimmed", "None"]
    readonly property var strengths: ["mild", "smooth", "balanced", "strong", "very strong"]

    function defaults() {
        return { size: 1, strength: 3, milk: 0, temperature: 72, sugar: 0, extraShot: false }
    }

    function isMilk(l) { return l === "milk" || l === "foam" }
    function wavy(l) { return l === "foam" || l === "cream" || l === "crema" }
    function hasMilk(drink) { return drink.layers.some(l => isMilk(l[0])) }

    // Stronger coffee is darker; oat and almond milk are creamier in colour.
    function color(liquid, o) {
        const dark = (Math.max(1, Math.min(5, o.strength)) - 3) * 0.08
        const shade = c => Qt.rgba(c[0] * (1 - dark) / 255, c[1] * (1 - dark) / 255, c[2] * (1 - dark) / 255, 1)
        const tints = [[255, 255, 255], [250, 236, 214], [246, 232, 218], [246, 248, 252], [255, 255, 255]]
        const t = tints[o.milk]
        const tint = c => Qt.rgba(c[0] * t[0] / 65025, c[1] * t[1] / 65025, c[2] * t[2] / 65025, 1)
        switch (liquid) {
        case "espresso": return shade([0x3b, 0x20, 0x14])
        case "crema": return shade([0xc4, 0x84, 0x48])
        case "water": return shade([0x5a, 0x33, 0x1e])
        case "milk": return tint([0xe9, 0xd6, 0xc0])
        case "foam": return tint([0xfb, 0xf3, 0xe8])
        case "chocolate": return Qt.rgba(0x5a / 255, 0x2e / 255, 0x1a / 255, 1)
        default: return Qt.rgba(1, 0xfa / 255, 0xf2 / 255, 1) // cream
        }
    }

    // The layers this drink pours with these options, as [liquid, share of the cup].
    function recipe(drink, o) {
        let layers = []
        for (const [l, f] of drink.layers) {
            if (o.milk === 4 && l === "foam") continue          // no milk: no foam,
            layers.push([o.milk === 4 && l === "milk" ? "water" : l, f]) // and water for milk
        }
        if (o.extraShot) {
            const coffee = layers.find(l => l[0] === "espresso" || l[0] === "water")
            if (coffee) coffee[1] += 0.1
        }
        const scale = [0.78, 1.0, 1.14][o.size]
        const total = layers.reduce((s, l) => s + l[1], 0) * scale
        const fit = total > 0.96 ? 0.96 / total : 1
        return layers.map(l => [l[0], l[1] * scale * fit])
    }

    // What's in the cup when `progress` (0..1) of the recipe has poured.
    function layersAt(recipe, progress, o) {
        const total = recipe.reduce((s, l) => s + l[1], 0)
        const poured = total * Math.max(0, Math.min(1, progress))
        let acc = 0
        const out = []
        for (const [l, f] of recipe) {
            const to = Math.min(acc + f, poured)
            if (to > acc) out.push({ from: acc, to: to, color: color(l, o), wavy: wavy(l) })
            acc += f
        }
        return out
    }

    function pouring(recipe, progress) {
        const total = recipe.reduce((s, l) => s + l[1], 0)
        let acc = 0
        for (const [l, f] of recipe) {
            acc += f
            if (progress * total < acc) return l
        }
        return ""
    }

    function stepName(liquid) {
        return ({ espresso: qsTr("Pulling the shot"), crema: qsTr("Crema forming"), water: qsTr("Adding hot water"),
                  milk: qsTr("Steaming the milk"), foam: qsTr("Spooning the foam"),
                  chocolate: qsTr("Melting chocolate"), cream: qsTr("Topping with cream") })[liquid] || ""
    }

    function price(drink, o) {
        const size = [-0.40, 0, 0.60][o.size]
        const shot = o.extraShot ? 0.60 : 0
        const milk = (o.milk === 1 || o.milk === 2) && hasMilk(drink) ? 0.40 : 0
        return drink.price + size + shot + milk
    }

    function money(v) { return "€" + v.toFixed(2) }

    function summary(drink, o) {
        const parts = [sizes[o.size] + " " + drink.name.toLowerCase(), strengths[o.strength - 1]]
        if (hasMilk(drink)) parts.push(o.milk === 4 ? "no milk" : milks[o.milk].toLowerCase() + " milk")
        parts.push(o.temperature + "°C")
        if (o.extraShot) parts.push("extra shot")
        if (o.sugar === 1) parts.push("1 sugar")
        else if (o.sugar > 1) parts.push(o.sugar + " sugars")
        return parts.join(" · ")
    }
}
