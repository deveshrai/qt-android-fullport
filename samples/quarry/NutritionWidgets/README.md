# Nutrition Widgets

Log meals in plain words ("two scrambled eggs, a slice of sourdough with butter and a flat
white") and see what they add up to: calories, macros, glycemic load and a Nutrition Facts
label; history, a meal plan, a food database with barcode lookup, and goals. With a language
model on your network, *Ask the AI* understands dishes the database doesn't know.

The Qt Widgets twin of the Qt Quick sample [Nutrition](../Nutrition): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    NutritionWidgets --meal "spag bol and a glass of red"

## Any screen size

Wide: a navigation rail, and the meal beside the day. Narrow: a bar along the bottom, one column. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `NutritionWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `nutrition.cpp`, `data/` | understanding meals, the diary, the plan (the Qt Quick twin's, without its QML macros) |
| `todaypage.cpp` | writing a meal, and the day |
| `charts.cpp`, `factslabel.cpp` | the painted parts: ring, bars, weight, the label |
| `foodspage.cpp` | the database: a `QTableView` with its own model and delegate |
| `historypage.cpp`, `planpage.cpp` | history and the plan |
| `goals.ui`, `ai.ui` | the goals, in Qt Designer |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
