# Photo Organizer

The photos in your folders as one library, by month, however many there are. A Qt Quick
port of PeroxIDE's [photo-organizer](https://github.com/deveshrai/perox-tools/tree/main/examples/photo-organizer).
It never changes a photo: favourites, albums and turns are kept by the app. Wide: a sidebar
and a wide grid. Phone: the navigation bar along the bottom and three columns.

- **The library**: every photo in your folders and the folders inside them (JPEG, PNG, WebP,
  GIF, TIFF, BMP), newest first, under a heading per month. The grid is a ListView of rows
  (`PhotoRows`), so only the rows near the screen exist. Thumbnails are made on Qt's thread
  pool and cached on disk (`thumbs.cpp`, an async image provider). A second start shows the
  cached library at once, and reads only new or changed files.
- **The viewer**: the photo at full size, upright by its EXIF orientation. Arrow keys,
  Escape, F (favourite) and I (details) work, and so do taps on the sides on a phone. The
  details: when it was taken, the camera and lens, the exposure, the size, the place (open
  it on a map), the albums it's in and the file. Show it in its folder, or open it in
  another app.
- **Favourites and albums**: add one photo from the viewer, or pick several in the library
  (Select, or a long press) and add them at once. An album opens like the library; take
  photos out of it the same way.
- **Turn** a photo a quarter at a time; the file stays as it was.
- **Duplicates**: files that are the same photo, byte for byte (same size, then SHA-1),
  wherever they are. The original (the shortest name) is kept; the others go to the trash
  unless you tick them.
- **Import** from a camera's card or a phone's folder: copies the new photos into your first
  folder, in year/month folders, and skips the ones you already have.
- **Delete** moves a photo to a `.trash` folder inside its library folder, which the library
  doesn't show and a file manager does. It asks twice.
- **Sample photos** on first start: 30 landscapes the app paints, with EXIF written by hand
  (`sample.cpp`, `exif.cpp`): cameras, exposures, some with places, a few favourites and an album.

`exif.cpp` reads the few EXIF tags shown (and writes them for the samples): no library needed.
The icons are Lucide's (ISC license), coloured by a small image provider (`icons.cpp`).

    appPhotoOrganizer --page albums|duplicates|settings
    appPhotoOrganizer --album 2        # an album (1 is Favourites)
    appPhotoOrganizer --view 3 --details 1
    appPhotoOrganizer --dups 1         # look for copies

Not done: HEIC (Qt has no reader for it everywhere), videos, place names.

There is a Qt Widgets version of the same app: [PhotoOrganizerWidgets](../PhotoOrganizerWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
