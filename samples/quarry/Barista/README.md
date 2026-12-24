# Barista

The touch panel of an espresso machine. Pick a drink, make it yours, press Brew, and watch
the cup fill: the beans grind, the shot pulls, the milk pours, the foam goes on top, and the
finished cup steams until it cools. A pure QML port of PeroxIDE's
[barista](https://github.com/deveshrai/perox-tools/tree/main/examples/barista), built and
run with Quarry on Android; the same source runs on desktop Qt (CMake).

- **Eight drinks**: espresso, doppio, americano, cappuccino, latte, flat white, macchiato,
  mocha. Each tile shows its cup, layer by layer, as it would come with your options.
- **Make it yours**: size, strength, milk (whole, oat, almond, skimmed, none), temperature,
  sugar, an extra shot. The cups, the summary and the price follow: no milk turns a
  cappuccino black, stronger coffee is darker, oat milk is creamier and costs a little more.
- **Brewing**: the machine's screen counts up and names each step, the stream takes the
  colour of what's pouring, and the water and bean gauges go down (Refill tops them up).

`appBarista --drink Mocha --size large --brew` starts brewing a large mocha.

## How it's made

| File | What's in it |
|---|---|
| `Coffee.qml` | the menu's recipes as layers; what options do to them; colours, price, summary (a singleton) |
| `Cup.qml` | the glass and saucer on a `Canvas`: each layer follows the tapered walls and rounded bottom, foam and crema get soft waves, steam sways and fades |
| `Machine.qml` | the screen, group head, portafilter, stream, cup, drip tray and gauges |
| `Main.qml` | the menu, the options, the total, and brewing (a `Timer` ticks while something moves) |
| `DrinkTile.qml`, `Gauge.qml`, `Segmented.qml` | a drink on the menu, a gauge, a row of choices |

Wide screens show the machine beside the menu; narrow ones put it on top and scroll.

Its Qt Widgets twin: [BaristaWidgets](../BaristaWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
