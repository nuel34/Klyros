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
- A focused security review found no confirmed exploitable vulnerability.
- It identified three uncertain risks: render/controller lifetime and
  ownership, libmpv configuration/script trust, and terminal/log exposure.
- The following hardening changes were applied and successfully rebuilt:
  - libmpv user configuration and script loading are disabled at startup;
  - libmpv terminal output is disabled and message logging is limited to warnings;
  - the render item guards null mpv handles/framebuffers;
  - the QML item/controller relationship clears and refreshes state when the
    controller is destroyed.
- The post-hardening offscreen startup smoke test remained running until the
  expected timeout exit `124`; no startup crash was observed in that check.
- Semgrep 1.190.0 was installed through pipx for local static-analysis use.
- A Semgrep `--config=auto` scan completed successfully on 10 tracked Git
  files: 52 rules ran, 0 findings, 0 blocking findings, and 0 scan errors.
- A follow-up full-project scan after fail-secure and URL-handling fixes again
  reported 0 findings across 10 tracked files with 52 rules.
- Required libmpv options are now checked and failure destroys/clears the
  handle before initialization continues. Initialization failure also
  destroys/clears the handle. Non-local QUrls are rejected.
- The follow-up project build succeeded and CTest found no tests. The
  offscreen startup smoke test remained running until the expected timeout
  exit 124.
- This session is running in WSL2 with WSLg (`DISPLAY=:0`,
  `wayland-0`, `/dev/dxg`) and is therefore capable of WSLg GPU smoke
  testing when the host Intel GPU/WSLg driver stack is available. WSLg is
  not equivalent to native X11 or native Wayland GPU validation.
- WSLg diagnostic packages are installed. `glxinfo -B` reports direct
  rendering through Mesa `llvmpipe` (software), not hardware acceleration.
  `vulkaninfo --summary` could not open `/dev/dri/renderD128`.
- Klyro remained running through 8-second timeouts under WSLg Wayland, XCB,
  and offscreen Qt backends; no startup exit occurred before timeout.
  This is not proof of hardware GPU rendering or native desktop behavior.
- Native bare-metal or properly GPU-passthrough Linux desktop sessions remain
  preferable for final X11/Wayland/GPU validation.
- The detailed JSON/text reports were written to `/tmp/klyro-semgrep.json`
  and `/tmp/klyro-semgrep.txt` for this session; they are temporary validation
  artifacts, not repository files.

## Repository and remote state

- The repository is hosted at `https://github.com/nuel34/Klyros.git`.
- `origin` is configured and `main` tracks `origin/main`.
- The remote/main history was merged with the local application initial commit.
- Earlier security hardening changes were pushed in commit `abb11fb`.
- Follow-up fail-secure libmpv option handling and explicit remote-URL
  rejection are currently local and not yet committed/pushed.
- Repository policy is to develop every fix, debug session, and feature on a
  dedicated branch and submit it through a pull request targeting `main`.
  Guidance is recorded in `CONTRIBUTING.md` and `.github/PULL_REQUEST_TEMPLATE.md`.
- The project memory update and Semgrep installation state are local until the
  next commit/push.
- GitHub CLI authentication was completed for `nuel34` in the earlier session.

## Remaining work

- Validate the application interactively on Wayland and X11.
- Test OpenGL/GPU rendering and identify platform-specific fallback or context
  needs.
- Test audio and representative media formats with real desktop playback.
- Complete thread/race/lifetime validation for the Qt render thread and libmpv.
- Validate malformed-media handling and consider fuzzing.
- Run/address/undefined-behavior sanitizers.
- Review whether disabling mpv configuration/scripts changes intended behavior
  and document any supported opt-in configuration policy.
- Commit and push the follow-up security fixes after final report review.
- Expand error reporting and handling.
- Add an automated test suite.
- Continue toward feature completeness; the current application is only a
  media-player foundation.

## Continuation guidance

Before changing playback or rendering behavior, check the current Qt and
libmpv versions and headers used by the target system. Keep CMake and README
dependency notes aligned, and distinguish build/startup validation from
interactive desktop playback validation.
After security or lifecycle changes, update this file and README status as
appropriate, rebuild, rerun smoke tests, and verify Git status before pushing.
