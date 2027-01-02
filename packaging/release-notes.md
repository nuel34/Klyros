A compact, keyboard-friendly media player for Linux, built with Qt 6 and libmpv.

| System | File | Install |
|---|---|---|
| Debian 13 | `…debian13_amd64.deb` | `sudo apt install ./<file>` |
| Ubuntu 26.04 | `…ubuntu26.04_amd64.deb` | `sudo apt install ./<file>` |
| Fedora 44 | `….fc44.x86_64.rpm` | `sudo dnf install ./<file>` |
| Arch | `…x86_64.pkg.tar.zst` | `sudo pacman -U <file>` |

64-bit Intel and AMD only. Older systems such as Ubuntu 24.04 have a Qt that is
too old. On Fedora, H.264 and some other formats need FFmpeg from RPM Fusion.

## New in this version

This is a security update, so please install it.

- **Old yt-dlp:** web pages are looked up with `yt-dlp`, and versions from before 2026.06.09 have
  known security holes. Playfern used to warn about them, and now it does not use them. Direct
  streams still play. The same goes for one that does not tell its version. If you see the message,
  update `yt-dlp`.
- **Settings:** other users of the computer could read the settings file while Playfern was open.
- The logo shows when nothing is playing.

Playfern was called Klyro until version 0.2.1. The package takes the place of Klyro's, and your
settings and history come along.

## Checking a download

The packages are signed with the key in `playfern-signing-key.asc`. It is the key of the
Klyro releases and carries that name. Its fingerprint is
`1666 C2C2 4F34 0AF0 6494 6097 4541 E0A1 407D 634F`.

- **Fedora:** `sudo rpm --import playfern-signing-key.asc`, then `rpm -K <file>`
- **Arch:** `sudo pacman-key --add playfern-signing-key.asc`, then
  `sudo pacman-key --lsign-key 1666C2C24F340AF0649460974541E0A1407D634F`. Keep the `.sig` file next to
  the package, and check it with `pacman-key --verify <file>.sig`.
- **Debian, Ubuntu:** `gpg --import playfern-signing-key.asc`, then
  `gpg --verify SHA256SUMS.asc SHA256SUMS` and `sha256sum --ignore-missing -c SHA256SUMS`
