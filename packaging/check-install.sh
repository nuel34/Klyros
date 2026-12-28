#!/bin/sh
# Installs the package from /out on a clean system, with only the dependencies
# it names, and checks that the player starts. Run in a throwaway container.
set -eu
out=${OUT:-/out}
. /etc/os-release
case $ID in
debian|ubuntu)
    apt-get update -q
    DEBIAN_FRONTEND=noninteractive apt-get install -qy --no-install-recommends "$out"/playfern_*"$ID$VERSION_ID"_*.deb ;;
fedora) dnf -qy install --setopt=install_weak_deps=False "$out"/playfern-*.fc"$VERSION_ID".*.rpm ;;
arch) pacman -Syu --noconfirm && pacman -U --noconfirm "$out"/playfern-*.pkg.tar.zst ;;
esac

test -f /usr/share/applications/playfern.desktop
test -f /usr/share/icons/hicolor/scalable/apps/playfern.svg
export QT_QPA_PLATFORM=offscreen QT_FORCE_STDERR_LOGGING=1 XDG_RUNTIME_DIR=/tmp
playfern --version
if ldd /usr/bin/playfern | grep 'not found'; then exit 1; fi

# A missing QML module ends the program at once; otherwise it runs until stopped.
status=0
timeout 8 playfern >/tmp/log 2>&1 || status=$?
cat /tmp/log
test "$status" = 124
if grep -E 'is not installed|not a type|unavailable|Cannot load' /tmp/log; then exit 1; fi
echo "Playfern starts on $PRETTY_NAME"
