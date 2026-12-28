# Playfern project notes

Called Klyro (repository Klyros) until 0.2.1. Never create a new repository named
Klyros: GitHub forwards the old links only while the name is free. The signing key and
its GitHub secret keep the old name, so that a check of an older release still works.

Decisions that are not obvious from the code. How to use, build and test it is
in README.md.

## Structure

- `PlaybackController` owns libmpv. All calls are asynchronous; results return
  as observed properties in `state` (mpv's names with `_` for `-`).
- `Session` joins playback with `Playlist`, `History` and saved settings.
- `MpvVideoItem` draws the video; `Thumbnailer` runs a second, silent mpv on its
  own thread for the seek bar previews.
- `DesktopIntegration` is MPRIS and the screen-saver inhibitor; `FilePicker` is
  the desktop portal.
- `qml/Main.qml` holds the one shortcut list, used for the keys and the F1 page.

## Traps already hit

- **A file must not load before the video renderer exists.** mpv then drops the
  picture and plays only sound. `load()` waits for `rendererReady()`. Only
  `render_tests`, which needs a real display, catches this.
- libmpv refuses to start unless `LC_NUMERIC` is `C`; Qt sets the user's locale.
- The renderer has to be freed before the player, so `main()` destroys the QML
  engine first.
- Passing the Wayland or X11 display to mpv is what allows hardware decoding
  without copying frames back.
- mpv's software renderer leaves the fourth byte of each pixel at zero, which Qt
  can read as transparent.
- In QML a property named `onSomething` is a signal handler, and `ContextMenu`
  is a Qt type.
- The player draws only on mpv's update callback. Calling `update()` from
  `render()` keeps the processor busy even when paused.
- mpv reports nothing for a change that is undone at once, so a value shown before
  mpv confirms it (`adjust()`) must also be replaced by `set()`.
- Listing audio devices opens PipeWire. Where it is installed but not running,
  libpipewire can deadlock while closing and hang mpv (seen on Ubuntu 26.04).
  The tests avoid it; the player itself cannot.
- `QQmlPropertyMap::valueChanged` is not sent for changes made in C++.
- `QCollator` ignores numeric order in the C locale.

## Policies

- mpv's own configuration and scripts stay disabled.
- Only local files and http/https addresses open, also from playlists and D-Bus
  (`Playlist::isWebAddress`). mpv knows other schemes that read devices or build
  filter graphs.
- mpv opens the entries of a web page's playlist by itself. The `on_load` hook in
  `PlaybackController` checks each one, as mpv before 0.42 did not (CVE-2026-123095).
- Web addresses are never written to the history, as they can hold tokens.
- Changes go through a branch and a pull request (CONTRIBUTING.md).
- Describe Playfern by what it does. Do not name or compare it to other players in the
  docs, app, store text or releases, and never copy their icons, skins or text.
- `main` only accepts a pull request that CodeQL (GitHub's default setup) has scanned.
- Release: raise the version in `CMakeLists.txt`, merge, then tag `main` as `v<version>`.
- Releases are signed by `packaging/sign.sh` with the GitHub secret `KLYRO_SIGNING_KEY`. The
  key belongs to Playfern alone and its private half must never enter a repository. A release
  stops if signing fails; never publish it unsigned.

## Not done yet

- X11 has not been tried, nor long sessions or damaged media beyond the tests.
- There are no packages for ARM, Flatpak or AppImage.
- Ideas: online subtitle search, second subtitle line, configurable keys,
  translations, playing discs.
- mpv detects playlists by content, not by name. `access-references=no` for local
  files is what stops a fake video from opening web addresses or other files, and
  the lavf protocol list does the same for streams. Keep `security_tests` passing.
