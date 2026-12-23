# Klyro

Klyro is a Linux-first media player built with Qt 6, QML, C++, and libmpv.

This repository currently contains the foundation for a native mpv-backed video
surface and basic transport controls. It is not a feature-complete replacement
for PotPlayer.

## Current status

- Opens local files from the command line or file picker.
- Provides basic play/pause, stop, and seek controls.
- Uses Qt Quick/QML for the UI.
- Uses libmpv for playback and a Qt Quick OpenGL framebuffer object for video
  rendering.
- The project builds successfully on Ubuntu 26.04 with Qt 6 and libmpv 0.41
  using the dependencies below.

## Linux build dependencies

The exact package names vary by distribution. Qt 6 development packages, CMake,
a C++20 compiler, libmpv development headers, and OpenGL development packages
are required. A typical Debian/Ubuntu setup starts with:

```text
qt6-base-dev qt6-declarative-dev libmpv-dev cmake g++ pkg-config libgl-dev
```

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/klyro
```

To open a local file at startup:

```sh
./build/klyro /absolute/path/to/media
```

## Verification

The application has been configured and built successfully with:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

An offscreen startup smoke test also ran successfully using:

```sh
QT_QPA_PLATFORM=offscreen timeout 10s ./build/klyro
```

The timeout is expected to terminate the otherwise-running application. This
is only a startup check; it does not validate interactive desktop rendering.
Wayland/X11 presentation, GPU rendering, audio, and media playback behavior
must be tested in an interactive desktop session on the target hardware.

## Current scope

- opens local files via command line or file picker
- basic play/pause/stop and seek controls
- Qt Quick/QML UI
- libmpv playback and Qt Quick OpenGL video rendering foundation

## Known limitations

- Interactive desktop and GPU behavior have not been validated here.
- No automated test suite is currently included.
- Media playback, error handling, and rendering should be exercised with
  representative local files before the foundation is considered stable.
