# Playfern Security Review Report

Playfern was called Klyro until version 0.2.1.

**Review date:** 2026-12-23

> **This first review covers 0.1.0 only.** Version 0.2.0 was tested separately;
> see the next section.

## Update after 0.3.0 (2027-01-01)

A review of the source, also done by Claude.

| Severity | Finding | Fix |
|---|---|---|
| Low | Playfern warned about a yt-dlp with known holes, but still gave it the page. It said nothing about one that did not tell its version, and mpv could turn to another program, such as `youtube-dl`. | The version is checked before yt-dlp gets its first page. One from before 2026.06.09, or of unknown age, is not used. Direct streams still play. Nothing but `yt-dlp` is used. |
| Low | `settings.ini` was readable by other users of the computer until Playfern was closed. | It is private from the start. |

## Update for 0.2.1 (2026-12-28)

A check of Playfern's libraries against public vulnerability lists, also done by Claude.

| Severity | Finding | Fix |
|---|---|---|
| High | A malicious web page looked up with yt-dlp could make the player open files on this computer and mpv's filter inputs (CVE-2026-123095, mpv before 0.42). The advisory says this can run code. Reproduced in Playfern with mpv 0.40 on Debian 13 and 0.41 on Fedora 44, and in mpv 0.41 on Ubuntu 26.04. | Playfern checks each address just before mpv opens it. Only the chosen media and web addresses pass, whatever the mpv version. |
| Low | Distributions may carry a yt-dlp with known holes. | Playfern says so when a web address is opened with one from before 2026.06.09. |

Remaining: mpv 0.42 also made its yt-dlp script stricter about subtitle text and
durations. Playfern cannot check those on older versions. They need a site whose
data passes through yt-dlp unchanged, and no such case is known.

## Security test of 0.2.0 (2026-12-26)

An attack test of Playfern's own code on one computer, against a local test
server. It was done by Claude, which also wrote the 0.2.0 code, so it is not an
independent review.

### Found and fixed

| Severity | Finding | Fix |
|---|---|---|
| High | A file named like a video, or a subtitle beside one, could really be a playlist. Opening it, or only previewing it, contacted web addresses or opened other local files. | References inside local files are refused. |
| Medium | A stream from a web server could make the player open local files. | Streams may only use web protocols. |
| Medium | Track and chapter titles were drawn as markup, so a title could load a web image. | Such text is always plain. |
| Low | A bookmark on a web address saved the address, with any password or token in it. | Web addresses cannot be bookmarked. |
| Low | A web address with a token could be shown as the title, on screen and over D-Bus. | The address without its query is shown. |
| Low | A file name containing a line break added an extra entry to a saved playlist. | Such names are left out. |
| Low | `settings.ini` was readable by other users of the computer. | Only the owner can read it. |
| Low | Reading a named pipe as a playlist could hang the player, and playlists had no entry limit. | Only regular files are read, up to 20,000 entries. |
| Low | The installed program looked for libraries beside itself. | Only system libraries are used; full RELRO and fortify are on. |

The position of the previous file could also be reported for a newly opened one.

### Checks

- `tests/security_tests.cpp` keeps these attacks as tests, run by CTest.
- 408 deliberately damaged files in 12 formats (`tests/media_probe.cpp`) and
  abuse of the D-Bus interface, with the address and undefined-behaviour
  sanitizers: no crash or memory error. libmpv, FFmpeg and Qt themselves were
  not built with sanitizers, so errors inside them could go unnoticed.
- Semgrep (`p/c`, `p/security-audit`, `p/secrets`): nothing reported. It has
  little support for QML.
- The Arch advisory list had no open entry for mpv, FFmpeg, libass, Qt or yt-dlp.

### Remaining risk

- FFmpeg, mpv and yt-dlp do the parsing and are not sandboxed: a flaw in them
  would run with the user's rights. Keep them updated.
- Opening a web address contacts that server and may start `yt-dlp`. An address
  may point into the local network.
- Any program in the user's session can control the player over D-Bus.
- Not tested: real sites through `yt-dlp`, damaged files with hardware decoding,
  X11, and long fuzzing.

## Review of 0.1.0

### Executive summary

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
