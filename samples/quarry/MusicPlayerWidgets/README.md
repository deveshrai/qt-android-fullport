# Music Player (Qt Widgets)

Albums, songs and podcasts from a folder on the device: covers, a queue with shuffle and repeat, a
sleep timer, and episodes to download. It opens where you left it. Comes with sample albums and a
sample podcast that the app makes itself.

The Qt Widgets twin of the Qt Quick sample [Music Player](../MusicPlayer): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    MusicPlayerWidgets --album 0 --play --now

## Any screen size

Wide: a sidebar, and every control in the player along the bottom. On a phone: a small player over the pages' bar. *Now Playing* fills the window. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `MusicPlayerWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `mainwindow.ui` | the window; `albumspage.ui`, `songspage.ui`, `podcastspage.ui`, `settingspage.ui`, `miniplayer.ui` and `nowplaying.ui` are its parts |
| `music.cpp` | the player: library, queue, podcasts, `QMediaPlayer`, and what's saved |
| `library.cpp` | reads the folder; `tags.cpp` reads each file's title, artist and picture |
| `podcasts.cpp` | podcast feeds |
| `itemviews.cpp` | one model for every list, and a delegate for each look: covers in columns, songs, episodes |
| `covers.cpp` | reads covers on other threads and keeps them |
| `controls.cpp` | the round buttons and the time bar |
| `sample.cpp` | writes the sample music and podcast |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes that follow the font, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`. The icons are Lucide's
(`icons/LICENSE-Lucide.txt`).
