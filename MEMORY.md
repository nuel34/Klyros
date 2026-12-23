# Klyro Project Memory

## Purpose

This file records the project's architectural direction, implementation
decisions, build findings, and unfinished work so future sessions can continue
from the current state. It is a working-memory summary, not a hidden or
verbatim record of reasoning.

## Application architecture

- The project is a Qt 6 Quick application named `klyro`.
- QML provides the application window and transport controls.
- `PlaybackController` owns the libmpv handle and exposes playback state and
  commands to QML.
- `MpvVideoItem` supplies a Qt Quick framebuffer object used as the OpenGL
  rendering surface for libmpv.
- CMake builds the executable and Qt QML module.

## Current implementation

- `src/main.cpp` creates the controller, registers `MpvVideoItem`, loads the
  `Klyro/Main` QML module, and opens a command-line media path when provided.
- `src/PlaybackController.cpp` initializes libmpv, observes time, duration,
  and pause state, processes mpv events, and provides open/play/pause/stop/
  seek operations.
- `qml/Main.qml` provides file selection, play/pause, stop, a seek slider, and
  the video item.

## Build and compatibility decisions

The documented Ubuntu dependencies are:

```text
qt6-base-dev qt6-declarative-dev libmpv-dev cmake g++ pkg-config libgl-dev
```

During validation on Ubuntu 26.04 with libmpv 0.41, two compatibility issues
were corrected:

1. This libmpv API exposes playback failures through `MPV_EVENT_END_FILE`
   (`mpv_event_end_file`) rather than `MPV_EVENT_ERROR`, so error handling uses
   that event and checks `MPV_END_FILE_REASON_ERROR`.
2. `mpv_set_property()` expects a mutable `void *` for its data argument.
   The pause flag passed for `togglePause()` is therefore mutable rather than
   `const`.

The Qt/libmpv OpenGL integration also required:

- converting Qt's `QFunctionPointer` to the callback's `void *` result;
- converting the Qt framebuffer handle to the integer expected by
  `mpv_opengl_fbo`.

## Validation performed

- Ubuntu package dependencies were installed successfully.
- CMake configuration completed successfully.
- `cmake --build build` completed successfully and produced `build/klyro`.
- An offscreen startup smoke test ran successfully and was terminated after
  the timeout; no desktop window or media playback was claimed by this check.

## Remaining work

- Validate the application interactively on Wayland and X11.
- Test OpenGL/GPU rendering and identify platform-specific fallback or context
  needs.
- Test audio and representative media formats with real desktop playback.
- Expand error reporting and handling.
- Add an automated test suite.
- Continue toward feature completeness; the current application is only a
  media-player foundation.

## Continuation guidance

Before changing playback or rendering behavior, check the current Qt and
libmpv versions and headers used by the target system. Keep CMake and README
dependency notes aligned, and distinguish build/startup validation from
interactive desktop playback validation.
