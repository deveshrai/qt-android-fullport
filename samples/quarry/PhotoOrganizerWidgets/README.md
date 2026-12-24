# Photo Organizer (Qt Widgets)

The photos in your folders as one library, by month: albums and favorites, a viewer with each
photo's details, finding copies, importing. The photos themselves are never changed. Comes with
sample photos.

The Qt Widgets twin of the Qt Quick sample [Photo Organizer](../PhotoOrganizer): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    PhotoOrganizerWidgets --view 3 --details 1

## Any screen size

As many photos across as fit; three on a phone, where the pages' bar is along the bottom and buttons keep only their icons. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `PhotoOrganizerWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `mainwindow.ui` | the window; `librarypage.ui`, `albumspage.ui`, `duplicatespage.ui`, `settingspage.ui`, `viewer.ui` and `albumpicker.ui` are its parts |
| `library.cpp` | the library: folders, albums, favorites, the trash, copies |
| `exif.cpp` | when, where and how a photo was taken |
| `photoviews.cpp` | the grid (a `QListView` whose delegate paints a month's heading or a row of photos), the albums and the copies |
| `thumbs.cpp` | makes thumbnails on other threads and keeps them on disk |
| `photoview.cpp` | one photo: swipe, or tap its sides |
| `sample.cpp` | paints the sample photos |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes that follow the font, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`. The icons are Lucide's
(`icons/LICENSE-Lucide.txt`).
