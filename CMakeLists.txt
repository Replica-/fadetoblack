cmake_minimum_required (VERSION 3.21)

# Build universal binaries on macOS
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()

project(f2bgl VERSION 1.0.3 LANGUAGES CXX)

set(DIST_PATH "${CMAKE_SOURCE_DIR}/dist")
set(LINUX_PKG_PATH "${DIST_PATH}/linux")
set(FREEDESKTOP_APP_ID "net.yellowkeycard.f2bgl")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(git_version)
get_version_from_git()

FILE(GLOB F2BGL_SOURCES src/*.cpp)
add_executable(f2bgl ${F2BGL_SOURCES})
# Windows: a windowed application, no console (the output goes to f2bgl.log)
if(WIN32)
    set_target_properties(f2bgl PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

find_package(SDL2 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(ZLIB REQUIRED)
find_package(WildMidi REQUIRED)
find_package(FluidSynth REQUIRED)

# WildMidi's CMake package does not export its include directory.
if(NOT WILDMIDI_INCLUDE_DIR)
    find_path(WILDMIDI_INCLUDE_DIR wildmidi_lib.h)
endif()

target_include_directories(f2bgl PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${OPENGL_INCLUDE_DIR}
    ${SDL2_INCLUDE_DIR}
    ${ZLIB_INCLUDE_DIR}
    ${WILDMIDI_INCLUDE_DIR}
    ${FLUIDSYNTH_INCLUDE_DIR}
)
# Prefer imported targets (they carry include paths), falling back to plain
# library names for distros whose packages don't ship CMake targets.
if(TARGET SDL2::SDL2)
    set(F2BGL_SDL2_LIB SDL2::SDL2)
    # SDL2main supplies WinMain on Windows
    if(WIN32 AND TARGET SDL2::SDL2main)
        set(F2BGL_SDL2_LIB SDL2::SDL2main SDL2::SDL2)
    endif()
else()
    set(F2BGL_SDL2_LIB SDL2)
endif()
if(TARGET OpenGL::GL)
    set(F2BGL_OPENGL_LIB OpenGL::GL)
else()
    set(F2BGL_OPENGL_LIB OpenGL)
endif()
if(TARGET WildMidi::libwildmidi)
    set(F2BGL_WILDMIDI_LIB WildMidi::libwildmidi)
else()
    set(F2BGL_WILDMIDI_LIB WildMidi)
endif()

target_link_libraries(f2bgl PRIVATE
    ${F2BGL_SDL2_LIB}
    ${F2BGL_OPENGL_LIB}
    ZLIB::ZLIB
    ${F2BGL_WILDMIDI_LIB}
    FluidSynth::libfluidsynth
)

include(install)
include(packaging)
