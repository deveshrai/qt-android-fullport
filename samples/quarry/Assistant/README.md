# Assistant

A Qt Quick port of PeroxIDE's ai-assistant sample: a chat assistant that runs on this
device. Its built-in engine runs language models in the app itself with
[llama.cpp](https://github.com/ggml-org/llama.cpp) (1.2.0, in `3rdparty/llama.cpp`, CPU
only): no server to install, and nothing sent anywhere.

- **A built-in engine.** Qwen2.5 models in GGUF, downloaded from Hugging Face in the Model
  tab with progress: 0.5B, 1.5B, Coder 1.5B and 3B. On a Galaxy Z Fold the 0.5B model
  writes about 66 tokens a second; on an Apple-silicon Mac about 124 (1.5B: about 60).
  What the model has already read stays in its context, so each turn reads only what's new.
- **Or a server**: Ollama, or any OpenAI-compatible server such as llama.cpp's
  `llama-server` or LM Studio, with a connection test.
- **Streaming**: answers appear as they're written; Stop ends one.
- **Tool calling**: a calculator, the clock and a web page reader come with it. The model
  calls them (several at once if it likes), sees the results and carries on; each call and
  result shows as a card.
- **MCP**: connect Model Context Protocol servers over HTTP (`http://…/mcp token`) or, on
  desktops, a command (`npx -y @modelcontextprotocol/server-filesystem ~/notes`). Their
  tools join the model's.
- **Project assistant**: choose a folder and the assistant can list, read and search its
  files, and nothing outside it, to answer about the code.
- **Plan, do, review**: a planner writes a plan using the tools there are, the assistant
  follows it, and a reviewer checks the answer and gives the final one.
- **Code**: code blocks with Copy and Save. **Chats** are kept (Qt SQL, SQLite).

On a phone the pages are Chat, Chats, Model, Tools and Project, with a bottom navigation
bar; wide, the chats sit beside the chat and Model & tools opens as a drawer; roomy, all
three are side by side.

    --ask "…"          a new chat with that question
    --tab N            open on a page: 0 Chat, 1 Model, 2 Tools, 3 Project
    --project DIR      choose a project folder
    --mcp "ADDRESS"    connect to an MCP server
    ASSISTANT_MODELS   a folder of models already downloaded elsewhere

## How it's made

- `llm.cpp`: the engines (llama.cpp in-process, Ollama, OpenAI-compatible), Qwen's chat
  format and tool calls; `agent.cpp`: a turn on the worker thread, with tools, and plan,
  do, review; `tools.cpp`: the built-in tools; `mcp.cpp`: MCP over HTTP and stdio;
  `net.cpp`: blocking HTTP for the worker thread; `store.cpp`: chats and settings;
  `assistant.cpp`: the app as QML sees it, and model downloads.
- QML: `Main.qml` (the three layouts), `ChatView`, `MessageView`, `Sessions`, `Panel`.

Models: Qwen2.5 by Alibaba Cloud (Apache 2.0, Qwen Research License for 3B: not for commercial use), from Hugging Face.
Icons: [Lucide](https://lucide.dev) (ISC). llama.cpp: MIT (`3rdparty/llama.cpp/LICENSE`).

There is a Qt Widgets version of the same app: [AssistantWidgets](../AssistantWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
