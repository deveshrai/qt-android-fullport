# Music Player

A Qt Quick port of PeroxIDE's music-player sample: a music and podcast player, dark and
responsive, playing with Qt Multimedia.

- **Music from a folder**, and the folders inside it: MP3, M4A, FLAC, Ogg (Vorbis, Opus) and
  WAV. Tags give titles, artists, albums and track order; covers come from inside the
  files or from a `cover.jpg` beside them. `tags.cpp` reads them from the files' own bytes
  (ID3v1/v2, MP4 atoms, FLAC and Vorbis comments, RIFF INFO), with each file's length.
  Tags are cached, so a large library opens quickly, and reading happens in the background.
- **Albums** as a grid of covers, each with its songs; **Songs** as one list you can search.
- **Podcasts**: paste a feed address to follow a show. Episodes list newest first, with
  their notes. Download one to hear it offline, or press play and it downloads first. It
  remembers how far you got, marks episodes played when they end, and shows how many are
  left to hear. Refresh looks for new episodes.
- **Playing**: a mini player under every page, and Now Playing with a big cover and what's
  next. Shuffle, repeat (the list or one song), previous and next for music; back 15 s and
  forward 30 s for podcasts. Drag the bar to seek. Volume, and a sleep timer: 15, 30 or 60
  minutes, or the end of this one.
- **Picks up where you left off**: the queue, the song and the place in it come back when
  the app opens again.
- **On a phone**: albums two across, the mini player above the nav bar, Now Playing full
  screen.

On its first run it makes its own sample content, so it can be shared freely: three short
albums of generated music (tagged WAV files with covers) and a sample podcast whose feed and
episodes are files. Choose your own music folder in Settings, and paste any podcast's feed
address to follow it.

    --page albums|songs|podcasts|settings   open on a page
    --album N   an album (--play plays it)
    --show N    a podcast
    --now       Now Playing

## How it's made

- `music.cpp`: the player as QML sees it: the library, podcasts, the queue around
  QMediaPlayer, the sleep timer, what's saved; `library.cpp`: the folder, its tags (cached)
  and its albums; `podcasts.cpp`: feeds and what you've heard; `tags.cpp`: tags, lengths and
  covers; `sample.cpp`: the sample music and podcast.
- QML: `Main.qml` (sidebar or nav bar), the four pages, `MiniPlayer`, `NowPlaying`.

On Android, Qt Multimedia uses Android's own media player. That backend reports where it
has got to only when asked, and ignores a seek until it is playing, so the app polls the
position while playing and keeps a place to start from until play begins.

Icons: [Lucide](https://lucide.dev) (ISC).

There is a Qt Widgets version of the same app: [MusicPlayerWidgets](../MusicPlayerWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
