A media player for Linux in the spirit of PotPlayer, built with Qt 6 and libmpv.

| System | File | Install |
|---|---|---|
| Debian 13 | `…debian13_amd64.deb` | `sudo apt install ./<file>` |
| Ubuntu 26.04 | `…ubuntu26.04_amd64.deb` | `sudo apt install ./<file>` |
| Fedora 44 | `….fc44.x86_64.rpm` | `sudo dnf install ./<file>` |
| Arch | `…x86_64.pkg.tar.zst` | `sudo pacman -U <file>` |

64-bit Intel and AMD only. Older systems such as Ubuntu 24.04 have a Qt that is
too old. On Fedora, H.264 and some other formats need FFmpeg from RPM Fusion.

The packages are not signed. To check a download:
`sha256sum --ignore-missing -c SHA256SUMS`
