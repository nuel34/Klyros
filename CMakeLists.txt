cmake_minimum_required(VERSION 3.21)

project(Klyro VERSION 0.2.0 LANGUAGES CXX
    DESCRIPTION "Media player for Linux with a playlist, previews and a key for every action"
    HOMEPAGE_URL "https://github.com/nuel34/Klyros")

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
option(KLYRO_COMPILE_QML "Compile QML ahead of time" ON)
if(NOT KLYRO_COMPILE_QML)
    set(KLYRO_QML_OPTIONS NO_CACHEGEN)
endif()

# Everything but main() is a library, so the tests drive the same code.
qt_add_library(klyrocore STATIC)
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
file(GLOB KLYRO_QML RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
foreach(file ${KLYRO_QML})
    get_filename_component(name ${file} NAME)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
qt_add_qml_module(klyrocore
    URI Klyro
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/Klyro
    ${KLYRO_QML_OPTIONS}
    QML_FILES ${KLYRO_QML}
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
target_include_directories(klyrocore PUBLIC src)
target_link_libraries(klyrocore PUBLIC
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::OpenGL Qt6::DBus PkgConfig::MPV)

qt_add_executable(klyro src/main.cpp)
target_compile_definitions(klyro PRIVATE KLYRO_VERSION="${PROJECT_VERSION}")
qt_add_resources(klyro icon PREFIX / BASE share FILES share/klyro.svg)
target_link_libraries(klyro PRIVATE klyrocore klyrocoreplugin)

enable_testing()
foreach(test core ui security)
    qt_add_executable(${test}_tests tests/${test}_tests.cpp tests/TestMedia.h)
    target_link_libraries(${test}_tests PRIVATE klyrocore klyrocoreplugin Qt6::Network Qt6::Test)
    add_test(NAME ${test} COMMAND ${test}_tests)
    set_tests_properties(${test} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1" TIMEOUT 90)
endforeach()

# Needs a real display, so it is built but not part of ctest.
qt_add_executable(render_tests tests/render_tests.cpp tests/TestMedia.h)
target_link_libraries(render_tests PRIVATE klyrocore klyrocoreplugin Qt6::Test)

# Tries files given on the command line, for checking formats and damaged media.
qt_add_executable(media_probe tests/media_probe.cpp)
target_link_libraries(media_probe PRIVATE klyrocore Qt6::Test)

install(TARGETS klyro RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/klyro.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/klyro RENAME copyright)
install(FILES share/klyro.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

include(cmake/Packaging.cmake)
