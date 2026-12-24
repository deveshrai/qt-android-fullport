# Pop Stencil (Qt Widgets)

Give it a picture: it finds the subject, turns it into pop art, and traces it into an SVG and a set
of stencils to cut and spray. The subject is found on the device by a small neural network
(downloaded once, 4.6 MB), run with ggml, llama.cpp's tensor library.

The Qt Widgets twin of the Qt Quick sample [Pop Stencil](../PopStencil): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    PopStencilWidgets --sample --view stencils

## Any screen size

Wide: the settings at the side. On a phone: the picture on top with its views as tabs, the settings below, *Export* along the bottom. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `PopStencilWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `mainwindow.ui` | the whole window |
| `studio.cpp` | the app's state, and the slow parts on other threads |
| `segmenter.cpp` | the neural network, built from its ONNX file with ggml |
| `pop.cpp` | the picture's tones and the palettes |
| `trace.cpp` | tones into smooth shapes, and SVG |
| `preview.cpp` | the picture, the stencils side by side, the palette buttons |
| `3rdparty/ggml` | ggml (MIT); `3rdparty/ggml.pri` builds it with qmake |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes that follow the font, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
