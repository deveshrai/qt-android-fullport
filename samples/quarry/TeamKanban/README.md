# Team Kanban

Boards of columns and cards for a team, with no server: each board is a JSON file in a
folder you can share. A Qt Quick (QML) port of PeroxIDE's
[team-kanban](https://github.com/deveshrai/perox-tools/tree/main/examples/team-kanban),
built and run with Quarry on Android; the same source builds on desktop Qt (CMake).

- **Boards** from a template: simple, software, content, or empty.
- **Drag and drop**: carry a card to any column and place (a line shows where it lands):
  press and hold on a touch screen, or just drag with a mouse. Or use ← Move / Move → in its
  panel.
- **Cards**: title, notes, labels, who's on it, a due date (red when late, amber when close),
  a checklist with its progress; edited in a side panel (the whole screen on a phone),
  saved when it closes.
- **Columns**: rename, reorder, a limit on how many cards they hold (the count turns red
  past it), delete.
- **Find**: search titles, notes and labels; *Mine*; *Due soon*.
- **My work**: every card you're on across all boards, by when it's due.
- **Sharing**: *Settings › Choose a folder* moves the boards into a synced folder. Every
  column, card, person and label carries when it last changed and by which device; saving
  merges with the file's copy item by item, so two people changing different cards both keep
  their work. The folder is checked every 3 seconds.
- **Export** a board as Markdown.

`appTeamKanban --page work`, `appTeamKanban --board "Website relaunch"`.

## Any screen size

Wide: a navigation rail and the columns side by side (scroll sideways for more). Narrow:
a tab bar at the bottom, and one column at a time with a tab per column. Sizes follow the
font (`FontMetrics`), not pixels.

## How it's made

| File | What's in it |
|---|---|
| `store.cpp` | the boards as JSON files: templates, sample boards, ordering, merging, polling (a `QML_SINGLETON`) |
| `Main.qml` | navigation and pages, the toast |
| `BoardsPage.qml`, `BoardPage.qml`, `WorkPage.qml`, `SettingsPage.qml` | the pages |
| `KanbanColumn.qml`, `CardItem.qml`, `CardPanel.qml`, `Chip.qml` | a column, a card (and dragging it), the card's panel, a label |
| `Theme.qml` | colours (a singleton) |

Its Qt Widgets twin: [TeamKanbanWidgets](../TeamKanbanWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
