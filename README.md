<div align="center">

<img src="share/playfern.svg" alt="The Playfern logo: a fern leaf in the shape of a play button" width="128" height="128">

# Playfern

**A compact, keyboard-friendly media player for Linux**

A dark window, a right-click menu for everything, a playlist beside the video,<br>
and a key for every action. Built with Qt 6 and libmpv.

[![Release](https://img.shields.io/github/v/release/nuel34/Playfern?color=17a34a)](https://github.com/nuel34/Playfern/releases/latest)
[![Licence](https://img.shields.io/github/license/nuel34/Playfern?color=17a34a)](LICENSE)
![Linux](https://img.shields.io/badge/platform-Linux-17a34a)

[**Download**](https://github.com/nuel34/Playfern/releases/latest) · [Features](#what-it-does) · [Keys](#main-keys) · [Install](#install) · [Build](#build)

<img src="docs/screenshot.png" alt="Playfern playing a video" width="820">

</div>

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
- **Web addresses** (Ctrl+U), http and https. Pages need `yt-dlp`
  from 2026.06.09 or newer, as older ones have known security holes.
- **Desktop**: media keys, and the screen stays on while a video plays.

Pictures are saved in `Pictures/Playfern`. Settings and history are in
`~/.config/playfern`; history can be turned off or cleared under Preferences.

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

## Install

Packages are on the [releases page](https://github.com/nuel34/Playfern/releases),
for 64-bit Intel and AMD computers. Download the one for your system, then:

```sh
sudo apt install ./playfern_*debian13_amd64.deb     # Debian 13
sudo apt install ./playfern_*ubuntu26.04_amd64.deb  # Ubuntu 26.04
sudo dnf install ./playfern-*.fc44.x86_64.rpm       # Fedora 44
sudo pacman -U playfern-*-x86_64.pkg.tar.zst        # Arch, fully updated
```

Playfern was called Klyro until 0.2.1. Its package takes the place of Klyro's, and your
settings and history come along.

Older releases such as Ubuntu 24.04 have a Qt that is too old. Fedora's own
FFmpeg leaves out some formats, H.264 among them; RPM Fusion has the full one.
Releases after 0.2.0 are signed; the release notes tell how to check a download.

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

`packaging/build.sh` builds, tests and packages it in a container; its first lines
show how. Pushing a tag such as `v0.2.0` publishes a release.

## Develop and test

```sh
cmake -S . -B build-dev -DCMAKE_BUILD_TYPE=Debug -DPLAYFERN_COMPILE_QML=OFF
cmake --build build-dev -j && ctest --test-dir build-dev -j2 --output-on-failure
```

The tests make their own clip with `ffmpeg` and run without a display or sound.
They have no OpenGL there, so after a change to drawing also run
`build-dev/render_tests` on a desktop: it checks that video really appears. `PLAYFERN_SHOTS=<folder>` makes the interface test save pictures of it.
See [CONTRIBUTING.md](CONTRIBUTING.md) for the change workflow.

## License

GPL-3.0-or-later, see [LICENSE](LICENSE).

## Known limits

- Needs OpenGL. Without it there is sound but no picture.
- No "always on top": Wayland leaves that to the desktop.
- Interface in English only.
