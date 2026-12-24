# Team Kanban Widgets

Boards of columns and cards for a team, with no server: each board is a JSON file in a folder
you can share. Drag cards between columns (with a finger: hold, then move), search and filter
them, give them labels, a person, a due date and a checklist; *My work* lists yours across all
boards; export a board as Markdown.

The Qt Widgets twin of the Qt Quick sample [TeamKanban](../TeamKanban): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    TeamKanbanWidgets --board "Website relaunch"

## Any screen size

Wide: a navigation rail and the columns side by side. Narrow: a bar along the bottom and one
column at a time, with a tab for each. A card opens at the side, or over the whole window. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `TeamKanbanWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `store.cpp` | the boards as files: templates, ordering, merging (the Qt Quick twin's, without its QML macros) |
| `cardlist.cpp` | a column's cards: a `QListView` with a delegate; scrolling by finger and carrying cards share its mouse events |
| `kanbancolumn.cpp`, `boardpage.cpp` | a column; the board, search, and where a carried card lands |
| `cardpanel.cpp`, `cardpanel.ui` | a card's details |
| `boardspage.cpp`, `workpage.cpp`, `settingspage.cpp` | the other pages |
| `newboard.ui`, `column.ui`, `settings.ui` | their forms, in Qt Designer |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
