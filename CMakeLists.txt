cmake_minimum_required(VERSION 3.21)

project(Playfern VERSION 0.3.0 LANGUAGES CXX
    DESCRIPTION "Media player for Linux with a playlist, previews and a key for every action"
    HOMEPAGE_URL "https://github.com/nuel34/Playfern")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 OpenGL DBus Network Test)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MPV REQUIRED IMPORTED_TARGET mpv)

qt_standard_project_setup(REQUIRES 6.8)
# Only the system's libraries, never ones found beside the installed program.
set(CMAKE_SKIP_INSTALL_RPATH ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_compile_options(-fstack-protector-strong "$<$<CONFIG:Release,RelWithDebInfo>:-U_FORTIFY_SOURCE;-D_FORTIFY_SOURCE=3>")
add_link_options(LINKER:-z,relro,-z,now)
add_compile_options("$<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>")

# Compiling the QML ahead of time makes the player start faster, but takes most
# of the build; turn it off while developing.
option(PLAYFERN_COMPILE_QML "Compile QML ahead of time" ON)
if(NOT PLAYFERN_COMPILE_QML)
    set(PLAYFERN_QML_OPTIONS NO_CACHEGEN)
endif()

# Everything but main() is a library, so the tests drive the same code.
qt_add_library(playferncore STATIC)
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
file(GLOB PLAYFERN_QML RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(file ${PLAYFERN_QML})
    get_filename_component(name ${file} NAME)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(share/playfern.svg PROPERTIES QT_RESOURCE_ALIAS playfern.svg)
qt_add_qml_module(playferncore
    URI Playfern
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/Playfern
    ${PLAYFERN_QML_OPTIONS}
    QML_FILES ${PLAYFERN_QML}
    RESOURCES share/playfern.svg
    SOURCES
        src/DesktopIntegration.cpp src/DesktopIntegration.h
        src/FilePicker.cpp src/FilePicker.h
        src/History.cpp src/History.h
        src/MpvVideoItem.cpp src/MpvVideoItem.h
        src/PlaybackController.cpp src/PlaybackController.h
        src/Playlist.cpp src/Playlist.h
        src/Session.cpp src/Session.h
        src/Thumbnailer.cpp src/Thumbnailer.h
)
target_include_directories(playferncore PUBLIC src)
target_link_libraries(playferncore PUBLIC
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::OpenGL Qt6::DBus PkgConfig::MPV)

qt_add_executable(playfern src/main.cpp)
target_compile_definitions(playfern PRIVATE PLAYFERN_VERSION="${PROJECT_VERSION}")
target_link_libraries(playfern PRIVATE playferncore playferncoreplugin)

enable_testing()
foreach(test core ui security)
    qt_add_executable(${test}_tests tests/${test}_tests.cpp tests/TestMedia.h)
    target_link_libraries(${test}_tests PRIVATE playferncore playferncoreplugin Qt6::Network Qt6::Test)
    add_test(NAME ${test} COMMAND ${test}_tests)
    set_tests_properties(${test} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1" TIMEOUT 90)
endforeach()

# Needs a real display, so it is built but not part of ctest.
qt_add_executable(render_tests tests/render_tests.cpp tests/TestMedia.h)
target_link_libraries(render_tests PRIVATE playferncore playferncoreplugin Qt6::Test)

# Tries files given on the command line, for checking formats and damaged media.
qt_add_executable(media_probe tests/media_probe.cpp)
target_link_libraries(media_probe PRIVATE playferncore Qt6::Test)

install(TARGETS playfern RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/playfern.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/playfern RENAME copyright)
install(FILES share/playfern.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

include(cmake/Packaging.cmake)
