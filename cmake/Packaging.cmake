# Debian and RPM packages, made by packaging/build.sh. Each is built on the
# release it is for, as library names and versions differ between them. The Arch
# package has its own PKGBUILD.
set(CPACK_PACKAGE_NAME playfern)
set(CPACK_PACKAGE_VENDOR "Playfern")
set(CPACK_PACKAGE_CONTACT "nuel34 <nuel34@users.noreply.github.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_STRIP_FILES ON)
set(PLAYFERN_PACKAGE_RELEASE 1 CACHE STRING "Package release, with the distribution's suffix")

# The linked libraries are found from the program. What only QML or Qt loads
# while running has to be named.
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_RELEASE "${PLAYFERN_PACKAGE_RELEASE}")
set(CPACK_DEBIAN_PACKAGE_SECTION video)
# Named Klyro until 0.2.1; installing Playfern takes its place.
set(CPACK_DEBIAN_PACKAGE_REPLACES "klyro")
set(CPACK_DEBIAN_PACKAGE_CONFLICTS "klyro")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
string(JOIN ", " CPACK_DEBIAN_PACKAGE_DEPENDS
    qml6-module-qtqml qml6-module-qtqml-models qml6-module-qtqml-workerscript
    qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-controls
    qml6-module-qtquick-shapes qml6-module-qtquick-templates
    qt6-svg-plugins qt6-wayland)
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "xdg-desktop-portal, yt-dlp")

set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_RELEASE "${PLAYFERN_PACKAGE_RELEASE}")
set(CPACK_RPM_PACKAGE_OBSOLETES "klyro < 0.3.0")
set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-or-later")
set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtdeclarative, qt6-qtsvg, qt6-qtwayland, hicolor-icon-theme")
set(CPACK_RPM_PACKAGE_SUGGESTS "yt-dlp")
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    /usr/share/applications /usr/share/icons /usr/share/icons/hicolor
    /usr/share/icons/hicolor/scalable /usr/share/icons/hicolor/scalable/apps)

include(CPack)
