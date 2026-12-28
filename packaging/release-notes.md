A compact, keyboard-friendly media player for Linux, built with Qt 6 and libmpv.

| System | File | Install |
|---|---|---|
| Debian 13 | `…debian13_amd64.deb` | `sudo apt install ./<file>` |
| Ubuntu 26.04 | `…ubuntu26.04_amd64.deb` | `sudo apt install ./<file>` |
| Fedora 44 | `….fc44.x86_64.rpm` | `sudo dnf install ./<file>` |
| Arch | `…x86_64.pkg.tar.zst` | `sudo pacman -U <file>` |

64-bit Intel and AMD only. Older systems such as Ubuntu 24.04 have a Qt that is
too old. On Fedora, H.264 and some other formats need FFmpeg from RPM Fusion.

## Security

0.2.1 closes a way for a malicious web page to open files on the computer through
mpv before 0.42 (CVE-2026-123095), which Debian 13, Ubuntu 26.04 and Fedora 44
still had at its release. Update if you open web addresses in Klyro.

## Checking a download

The packages are signed with the key in `klyro-signing-key.asc`. Its fingerprint is
`1666 C2C2 4F34 0AF0 6494 6097 4541 E0A1 407D 634F`.

- **Fedora:** `sudo rpm --import klyro-signing-key.asc`, then `rpm -K <file>`
- **Arch:** `sudo pacman-key --add klyro-signing-key.asc`, then
  `sudo pacman-key --lsign-key 1666C2C24F340AF0649460974541E0A1407D634F`. Keep the `.sig` file next to
  the package, and check it with `pacman-key --verify <file>.sig`.
- **Debian, Ubuntu:** `gpg --import klyro-signing-key.asc`, then
  `gpg --verify SHA256SUMS.asc SHA256SUMS` and `sha256sum --ignore-missing -c SHA256SUMS`
