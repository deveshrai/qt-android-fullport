# JS Pad

A small JavaScript editor with syntax highlighting and a console that runs your code. A Qt
Widgets port of PeroxIDE's
[js-pad](https://github.com/deveshrai/perox-tools/tree/main/examples/js-pad); built and run
with Quarry on Android, and the same source builds on desktop Qt (CMake).

- **The editor** (`codeeditor.cpp`): JetBrains Mono (bundled as a Qt resource), line
  numbers, the current line marked, Tab indents, Return keeps the indentation (one more
  after `{`), bigger and smaller text (Ctrl+= / Ctrl+-).
- **Highlighting** as you type (`jshighlighter.cpp`, a `QSyntaxHighlighter`): keywords,
  strings and template literals with their `${…}`, numbers, comments (also across lines),
  regular expressions, function names, built-ins, properties.
- **Run** (Ctrl+R) runs the file in Qt's JavaScript engine, `QJSEngine`, on a worker thread
  (`jsrunner.cpp`): `console.log`, `info`, `warn` and `error` in their colours, errors in red
  with their line, promises and `setTimeout`. A script still running after 5 seconds is
  stopped (Stop does it sooner).
- **The console's input line** evaluates more JavaScript in the file's scope, with history.
- **Files**: New, Open, Save, Save As, a prompt before unsaved changes are lost, and five
  examples (File › Examples). `JsPad file.js --run`, `JsPad --example Promises --run`.

## QJSEngine is not Boa

The original runs scripts in Boa. Qt's engine (the one QML uses) is ES2016-ish, so the
examples were adapted:

| Missing in QJSEngine | What the port does |
|---|---|
| `BigInt` (`0n`) | the Fibonacci generator uses Numbers |
| class fields (`static count = 0`) | `Shape.count = 0` after the class |
| `async` / `await` | the Promises example uses `.then()` and `setTimeout` |
| `globalThis` | defined by JS Pad |
| a top-level scope shared between evaluations | top-level `let`, `const` and `class` (at column 0) run as `var`, so the console sees them |

## Any screen size

The editor sits over the console in a splitter; the toolbar and menus fit a phone. On
Android the console scrolls with a finger (`QScroller`); the editor keeps drag-to-select.

Font: [JetBrains Mono](https://www.jetbrains.com/lp/mono/) (no-ligatures cut), SIL Open Font
License (`fonts/OFL.txt`).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
