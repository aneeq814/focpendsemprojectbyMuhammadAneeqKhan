# Runtime assets

The game is fully playable without any external images or audio. Its weapon icons,
paper targets, desk, clipboard, rank patches and stamps are drawn with raylib shapes.
The two bundled Barlow Semi Condensed fonts are under the SIL Open Font License;
see `fonts/OFL.txt`. If a font is unavailable, the application uses raylib's default font.

## Optional results music

No MP3 accompanied the supplied specification and vault reference. No GTA music is
included, downloaded or substituted in this project.

To use the track you provide, name it **gta6_theme.mp3** and place it here before building.
CMake copies this directory to `build/bin/assets/`. Alternatively, put the MP3 directly
in `assets/` beside the built executable, or run:

```sh
./build/bin/shooting_range --music /absolute/path/to/your/track.mp3
```

Only use a recording you have permission to use. The results screen loops the stream;
**M** or its paper tab pauses/resumes it. Retry, Next Drill and Menu stop playback.
The muted preference persists for the lifetime of the application. Missing, invalid
or unavailable audio is reported on the clipboard and never prevents playing.

Asset discovery tries `assets/` beside the executable first, then `assets/` in the
working directory, then `../assets/` relative to the executable. Nothing depends on
an absolute build-machine path.
