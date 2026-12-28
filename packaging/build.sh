#!/bin/sh
# Builds, tests and packages Playfern for the distribution it runs on. Meant for a
# throwaway container, as root, since it installs what it needs:
#   podman run --rm -v "$PWD:/src:ro" -v "$PWD/dist:/out" debian:13 /src/packaging/build.sh
# The package is left in /out.
set -eu
src=$(cd "$(dirname "$0")/.." && pwd)
out=${OUT:-/out}
jobs=${PLAYFERN_JOBS:-$(nproc)}
. /etc/os-release

build() { # generator, release
    cmake -S "$src" -B /build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
        -DPLAYFERN_PACKAGE_RELEASE="$2"
    cmake --build /build --parallel "$jobs"
    ctest --test-dir /build --output-on-failure -j3
    (cd /build && cpack -G "$1")
}

case $ID in
debian|ubuntu)
    export DEBIAN_FRONTEND=noninteractive
    apt-get update -q
    apt-get install -qy --no-install-recommends cmake make g++ pkg-config file dpkg-dev ffmpeg \
        qt6-base-dev qt6-declarative-dev qt6-svg-dev libmpv-dev libgl-dev \
        qml6-module-qtqml-models qml6-module-qtqml-workerscript qml6-module-qtquick-window \
        qml6-module-qtquick-controls qml6-module-qtquick-shapes qml6-module-qtquick-templates \
        qt6-svg-plugins
    build DEB "1~$ID$VERSION_ID"
    cp /build/*.deb "$out"
    ;;
fedora)
    # Fedora's own ffmpeg cannot make the H.264 clip the tests play.
    dnf -qy install "https://mirrors.rpmfusion.org/free/fedora/rpmfusion-free-release-$VERSION_ID.noarch.rpm"
    dnf -qy install --setopt=install_weak_deps=False --allowerasing cmake make gcc-c++ rpm-build ffmpeg \
        qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtsvg-devel mpv-devel mesa-libGL-devel
    build RPM "1.fc$VERSION_ID"
    cp /build/*.rpm "$out"
    ;;
arch)
    pacman -Syu --noconfirm --needed base-devel cmake ffmpeg mpv qt6-base qt6-declarative qt6-svg qt6-wayland
    PLAYFERN_VERSION=$(sed -n 's/^project(Playfern VERSION \([0-9.]*\).*/\1/p' "$src/CMakeLists.txt")
    export PLAYFERN_VERSION PLAYFERN_SOURCE="$src" PLAYFERN_JOBS="$jobs"
    # makepkg refuses to run as root.
    id builder >/dev/null 2>&1 || useradd -m builder
    install -d -o builder /build
    install -o builder -m644 "$src/packaging/arch/PKGBUILD" /build/PKGBUILD
    (cd /build && runuser -u builder -- makepkg)
    cp /build/*.pkg.tar.zst "$out"
    ;;
*)
    echo "No package is made for $ID" >&2
    exit 1
    ;;
esac
