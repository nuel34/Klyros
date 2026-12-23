cmake_minimum_required(VERSION 3.21)

project(Klyro VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick OpenGL)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MPV REQUIRED IMPORTED_TARGET mpv)

qt_add_executable(klyro
    src/main.cpp
    src/PlaybackController.cpp
    src/MpvVideoItem.cpp
)

qt_add_qml_module(klyro
    URI Klyro
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_include_directories(klyro PRIVATE src)
target_link_libraries(klyro PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::OpenGL
    PkgConfig::MPV
)

target_compile_options(klyro PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)
