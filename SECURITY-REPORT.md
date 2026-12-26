# Klyro Security Review Report

**Review date:** 2026-12-23

> **Later change (2026-12-26, version 0.2.0).** This review covers 0.1.0. Since
> then http and https addresses can be opened on request, resolved with `yt-dlp`
> where needed; every other scheme is still refused. The player also gained a
> D-Bus interface (MPRIS), playlist parsing and a private history file. Tests
> cover the address and playlist rules. The new code has not had a separate
> security review.

## Executive summary

The full source and static security review found no confirmed exploitable
vulnerability in the reviewed project. Two actionable hardening concerns were
identified and fixed:

- required libmpv isolation/startup options are now checked, and failures
  stop initialization fail-secured;
- non-local QUrls are rejected explicitly instead of being converted through
  local-file handling.

This report does not assert that the application or upstream libmpv/media
parsers are free from vulnerabilities. Interactive desktop use, untrusted media
processing, sanitizer runs, and upstream dependency analysis remain outside
verified coverage.

## Scope

Reviewed:

- `CMakeLists.txt`
- `qml/Main.qml`
- `src/main.cpp`
- `src/PlaybackController.h`
- `src/PlaybackController.cpp`
- `src/MpvVideoItem.h`
- `src/MpvVideoItem.cpp`
- tracked-file status and repository configuration

Checks performed:

- dedicated security-review agent
- Semgrep `1.190.0` with `--config=auto`
- CMake build
- CTest discovery
- offscreen startup smoke test
- repository secret, shell execution, URL handling, logging, and libmpv sink searches
- ELF hardening inspection of the built executable

## Findings

| Severity | Status | Location | Finding | Result |
|---|---|---|---|---|
| Low | Fixed | `src/PlaybackController.cpp:31-45` | Required libmpv options were not checked and initialization failure continued. | Startup now checks required options and fail-secures on option or initialization failure. |
| Low | Fixed | `src/PlaybackController.cpp:107-117` | Non-local URLs were converted into local-path handling. | `openUrl()` now rejects invalid URLs and all non-local URLs explicitly. |

No confirmed critical, high, or medium exploitable findings were established.

### 1. Required libmpv option and initialization failures

**Status:** Fixed.

Before the fix, `mpv_set_option_string()` results were ignored and
`mpv_initialize()` failure emitted an error but execution could continue.
The application now checks the option table for `config`, `load-scripts`,
`terminal`, logging, and rendering/startup options. Failure emits an error,
destroys libmpv, and clears the handle; initialization failure follows the same
fail-secure cleanup.

**Residual validation:** inject or emulate option/API failures and verify no
playback or script/config state is reachable after cleanup.

### 2. Remote URL handling

**Status:** Fixed.

`openUrl()` now rejects empty or invalid URLs and rejects every non-local URL,
returning a user-visible error. The application has no declared remote-media
policy, so enabling remote playback would require separate scheme allowlisting
and network policy.

**Residual validation:** test `file`, `http`, `https`, malformed URLs,
credentials, and custom schemes.

## Security areas reviewed

### Memory safety and threading

No high-confidence C++ memory-safety, use-after-free, or undefined-behavior
finding was identified in source review. The libmpv core and render-thread
ownership contract should still be validated interactively, with races and
long-running lifetime tests.

### QML and Qt

No privileged IPC, network server, SQL, deserialization, or shell-execution
surface was identified. Controller destruction handling is present for the QML
video item.

### libmpv and media handling

No direct shell-command construction was identified; file loads use an argv
array. Terminal output is disabled and logging is limited to warnings. Script
and user configuration loading are disabled. Upstream media-parser exposure
remains dependent on untrusted-media testing.

### Secrets and supply chain

No credential or secret patterns were found in tracked source. CMake uses
system-discovered Qt/libmpv dependencies; no remote download or pinned lockfile
is present. Supply-chain reproducibility could be improved with dependency
documentation, lock/pinning policy, and CI.

## Validation results

| Check | Result |
|---|---|
| CMake build | Passed |
| CTest | No tests registered |
| Semgrep auto | 52 rules, 10 tracked files, 0 findings, 0 blocking, 0 errors |
| Offscreen startup | Process remained running until expected timeout exit 124; no startup crash |
| Interactive desktop/GPU | Not verified |
| Untrusted media/fuzzing | Not performed |
| Sanitizers/race/UB tooling | Not performed |

## Recommendations

1. Add a test harness for `openUrl()` and libmpv startup failures.
2. Run AddressSanitizer, UndefinedBehaviorSanitizer, and thread/race tooling.
3. Test representative and malformed media on X11 and Wayland with real GPU/audio.
4. Pin or document supported Qt/libmpv dependency versions.
5. Add CMake/CTest and Semgrep checks to CI.
6. Decide whether remote media playback is a supported product feature; if it
   is, define explicit schemes, credential/redirect policy, and network tests.

## Limitations

Static analysis cannot prove absence of upstream parser vulnerabilities or
runtime-only defects. The result is limited to the available source/build,
Semgrep rules, and an offscreen smoke test. Interactive, media-fuzzing,
sanitizer, and upstream dependency validation are required for stronger
assurance.
