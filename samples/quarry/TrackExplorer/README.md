# Track Explorer

Runs, rides, hikes and walks from GPX and FIT files, on a map and in 3D. A Qt Quick port of
PeroxIDE's [track-explorer](https://github.com/deveshrai/perox-tools/tree/main/examples/track-explorer).
Wide: the activities in a sidebar, the map, profile and numbers side by side. Narrow: tabs.

- **Import** GPX (phones, Strava, Komoot, Garmin Connect) and FIT files (Garmin, Wahoo,
  Coros). A GPX file with several tracks gives several activities; one you already have is
  skipped. `track.cpp` reads and writes both (FIT by a small decoder that follows the
  format's definitions and skips the rest, developer fields included).
- **The list**: every activity, newest first, and the last 30 days added up.
- **The map**: OpenStreetMap tiles (`MapView`, a `QQuickPaintedItem`), the track coloured by
  speed, heart rate or height. Drag, pinch, scroll or double-click; one button fits the
  track. Sharp screens get tiles a zoom deeper.
- **The elevation profile**, linked to the map: drag along it and the point moves on the map
  with its distance, height, time and heart rate.
- **The numbers**: distance, moving and elapsed time, pace (speed on a bike), climb counted
  past a 3 m threshold, highest point, heart rate, power, top speed; splits per kilometre or
  mile; time in five heart-rate zones from your maximum.
- **3D** (`TerrainView`): the ground around the track from Terrarium elevation tiles, shaded,
  with the track on it. Drag to turn, pinch or scroll to zoom, fly around, heights up to ×3.
  Offline, the ground is estimated from the track's own heights. Drawn with QPainter, so it
  needs no 3D module.
- **Offline**: tiles are kept once fetched, and can be turned off in Settings.
- **Export** an activity as GPX; **Delete** asks twice. Kilometres or miles, maximum heart
  rate.
- **Samples** on first start: a hike above Lauterbrunnen, a run along the Thames, a ride
  near Girona (as FIT) and a walk in Lisbon, made by the app.

    appTrackExplorer --page map --open 3 --cursor 0.4   # the third activity, cursor 40 % along
    appTrackExplorer --offline                          # fetch no tiles this time

There is a Qt Widgets version of the same app: [TrackExplorerWidgets](../TrackExplorerWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
