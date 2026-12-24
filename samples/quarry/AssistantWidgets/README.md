# Assistant (Qt Widgets)

A chat assistant that runs on the device, with llama.cpp: download a model once, and nothing is sent
anywhere. It can call tools (a calculator, the clock, web pages, a project's files, MCP servers), and
it can also use Ollama or any OpenAI-compatible server.

The Qt Widgets twin of the Qt Quick sample [Assistant](../Assistant): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    AssistantWidgets --ask "What time is it?"   --tab 1

## Any screen size

Wide: the chats, the conversation, and Model, Tools and Project side by side. A little narrower, those take the chats' place when you ask for them. On a phone: one page at a time. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `AssistantWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `mainwindow.ui` | the window; `sessionspage.ui`, `chatpage.ui`, `modelpage.ui`, `toolspage.ui` and `projectpage.ui` are its parts |
| `assistant.cpp` | the app's state: chats, models and their downloads, settings |
| `agent.cpp` | answering, on another thread: the model, the tools it calls, plan-do-review |
| `llm.cpp` | the three engines: llama.cpp in the app, Ollama, OpenAI-compatible servers |
| `tools.cpp` | the tools; `mcp.cpp` talks to MCP servers |
| `store.cpp` | the chats, in SQLite |
| `messageview.cpp` | one message: Markdown, code with *Copy* and *Save*, tool calls. While an answer is written, only its last part changes |
| `composer.cpp` | where you write: grows with the text |
| `3rdparty/llama.cpp` | llama.cpp (MIT); `3rdparty/llama.pri` builds it with qmake |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes that follow the font, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`. The icons are Lucide's
(`icons/LICENSE-Lucide.txt`).
