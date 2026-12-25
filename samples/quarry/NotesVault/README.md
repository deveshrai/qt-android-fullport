# Notes Vault

Notes in a folder of plain Markdown files, written in Markdown and read formatted. A Qt
Widgets port of PeroxIDE's
[notes-vault](https://github.com/deveshrai/perox-tools/tree/main/examples/notes-vault),
built and run with Quarry on Android; the same source builds on desktop Qt (CMake).

- **Edit, Split or Read**: the reading view is Qt's own Markdown (`QTextBrowser::setMarkdown`):
  headings, emphasis, strike-through, code, links, lists, quotes, code blocks. Notes save
  themselves a moment after you stop typing.
- **Tasks**: `- [ ]` items are boxes you tick in the reading view.
- **Links between notes**: `[[Another note]]` or `[[Another note|its label]]`. Each note lists
  the notes that link to it, and its links to notes not written yet (one tap writes them).
  Renaming a note (its title field) rewrites the links to it.
- **Search as you type** through every note (the last word counts as a prefix, titles count
  most), matching words in bold; `#work` filters by tag. **Folders** narrow the list.
- **Tags** page, **Today's note** (`Daily/<date>.md`), a **trash** (`.trash`), and
  **Settings › Choose a folder** for any folder of Markdown (an Obsidian vault, say).
- **Other apps**: a note changed on disk shows up within 2 seconds; if you were editing it,
  a bar asks which version to keep.

## Any screen size

Wide: a rail, the list and the note side by side. Below 760 px: tabs along the bottom and
one screen at a time (the list, then the note; ‹ Notes or Android's Back returns). On
Android the list, reading view and tags scroll with a finger (`QScroller`).

## How it's made

The window is a Designer form (`mainwindow.ui`); `mainwindow.cpp` gives it its behavior.

| File | What's in it |
|---|---|
| `vault.cpp` | the folder: scanning, search, tags, backlinks, renames that carry links along, trash, polling for changes |
| `markdown.cpp` | titles, tags and links of a note; the Markdown the reading view shows (links, tags and tasks as clickable anchors) |
| `samples.h` | the sample notes a new vault starts with |
| `mainwindow.ui` | the rail, list, note, Tags and Settings pages |
| `mainwindow.cpp` | what they do: the list's HTML item delegate, editing and saving, links, and the responsive layout |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
