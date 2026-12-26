# Klyro

A media player for Linux in the spirit of PotPlayer: a compact dark window,
a right-click menu for everything, a playlist beside the video, and a key for
every action. Built with Qt 6 and libmpv.

## What it does

- **Plays** whatever mpv plays, decoded on the graphics chip where possible.
- **Playlist** (F6): opening one file brings in the rest of its folder in natural
  order. Search, drag to reorder, shuffle, repeat all or one, save as M3U.
- **Resumes** each file where it was left, with bookmarks and recent files.
- **Seek bar** with picture previews, chapter marks and bookmarks.
- **Control panel** (F7): picture settings, a 10-band equalizer, loudness
  levelling, audio and subtitle sync, speed.
- **Subtitles**: tracks in the file, matching files beside it, or any you add or
  drop on the window. Timing, size and position can be changed.
- **More**: repeat a section, step by frame, save a picture, crop to fill,
  rotate, aspect ratio, media information.
- **Web addresses** (Ctrl+U), http and https. Pages need `yt-dlp`.
- **Desktop**: media keys, and the screen stays on while a video plays.

Pictures are saved in `Pictures/Klyro`. Settings and history are in
`~/.config/klyro`; history can be turned off or cleared under Preferences.

## Main keys

F1 shows the full list in the player.

| Key | Action |
|---|---|
| Space, or click | Play or pause |
| Enter, or double-click | Full screen |
| Left / Right | 5 seconds; with Ctrl 30, with Shift 60 |
| Up / Down, or wheel | Volume |
| Page Up / Page Down | Previous / next file |
| X / C / Z | Slower / faster / normal speed |
| D / F | Previous / next frame |
| `[` / `]` / `\` | Repeat from here / to here / stop |
| `,` / `.` | Subtitles earlier / later |
| A / L | Next audio / subtitle track |
| P / G | Bookmark / go to time |
| Ctrl+E | Save picture |
| F3 / F2 / Ctrl+U | Open files / folder / web address |
| F6 / F7 / Tab | Playlist / control panel / information |

## Build

Needs Qt 6.8 or newer, libmpv, CMake and a C++20 compiler.

```sh
# Arch
sudo pacman -S --needed base-devel cmake qt6-base qt6-declarative qt6-svg qt6-wayland mpv
# Debian and Ubuntu
sudo apt install qt6-base-dev qt6-declarative-dev qt6-svg-dev libmpv-dev cmake g++ pkg-config libgl-dev \
    qml6-module-qtquick-controls qml6-module-qtquick-shapes qml6-module-qtquick-templates

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
cmake --install build --prefix ~/.local
```

The Arch packages are the ones it is developed with; the Debian list is untested.

## Develop and test

```sh
cmake -S . -B build-dev -DCMAKE_BUILD_TYPE=Debug -DKLYRO_COMPILE_QML=OFF
cmake --build build-dev -j && ctest --test-dir build-dev -j2 --output-on-failure
```

The tests make their own clip with `ffmpeg` and run without a display or sound.
They have no OpenGL there, so after a change to drawing also run
`build-dev/render_tests` on a desktop: it checks that video really appears. `KLYRO_SHOTS=<folder>` makes the interface test save pictures of it.
See [CONTRIBUTING.md](CONTRIBUTING.md) for the change workflow.

## Known limits

- Needs OpenGL. Without it there is sound but no picture.
- No "always on top": Wayland leaves that to the desktop.
- Interface in English only.
