# Android SDL3 (pinned 3.4.18) as a subproject of the root CMake build.
#
# This file is included BEFORE the root target's compile options/definitions,
# so SDL3 is not built with GE's decompiled-code flags (-ffreestanding,
# VERSION_US, ...). third_party/SDL3 is not committed; run
# cmake/bootstrap-sdl3.sh to materialise it.
#
# The Android shell's Gradle build packages BOTH shared libraries this build
# produces: libmain.so (the game) and libSDL3.so (SDLActivity loads "SDL3"
# before "main" in getLibraries()).

if(NOT ANDROID)
    return()
endif()

set(GE_SDL3_ROOT "${CMAKE_SOURCE_DIR}/third_party/SDL3"
    CACHE PATH "Pinned SDL3 3.4.18 source checkout (Android)")

if(NOT EXISTS "${GE_SDL3_ROOT}/CMakeLists.txt")
    message(FATAL_ERROR
        "Android build needs SDL3 3.4.18 at ${GE_SDL3_ROOT}.\n"
        "Run: sh cmake/bootstrap-sdl3.sh\n"
        "(third_party/ is git-ignored; never commit the dependency.)")
endif()

file(STRINGS "${GE_SDL3_ROOT}/include/SDL3/SDL_version.h" _sdl_ver_lines
     REGEX "#define SDL_(MAJOR|MINOR|MICRO)_VERSION[ \t]")
string(REGEX MATCH "SDL_MAJOR_VERSION[ \t]+([0-9]+)" _m "${_sdl_ver_lines}")
set(_sdl_major "${CMAKE_MATCH_1}")
string(REGEX MATCH "SDL_MINOR_VERSION[ \t]+([0-9]+)" _m "${_sdl_ver_lines}")
set(_sdl_minor "${CMAKE_MATCH_1}")
string(REGEX MATCH "SDL_MICRO_VERSION[ \t]+([0-9]+)" _m "${_sdl_ver_lines}")
set(_sdl_micro "${CMAKE_MATCH_1}")
if(NOT _sdl_major STREQUAL "3" OR NOT _sdl_minor STREQUAL "4" OR NOT _sdl_micro STREQUAL "18")
    message(FATAL_ERROR
        "Android build pins SDL3 3.4.18, found ${_sdl_major}.${_sdl_minor}.${_sdl_micro} "
        "at ${GE_SDL3_ROOT}. Re-run cmake/bootstrap-sdl3.sh.")
endif()

# libSDL3.so + libmain.so, matching SDL3's own android-project layout.
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(SDL_DISABLE_UNINSTALL ON CACHE BOOL "" FORCE)
set(SDL_ANDROID_JAR OFF CACHE BOOL "" FORCE)
set(SDL_OPENGLES ON CACHE BOOL "" FORCE)
set(SDL_VULKAN ON CACHE BOOL "" FORCE)
set(SDL_GPU ON CACHE BOOL "" FORCE)

add_subdirectory("${GE_SDL3_ROOT}" "${CMAKE_BINARY_DIR}/third_party/SDL3" EXCLUDE_FROM_ALL)

# 16 KB page alignment (Android 15+ arm64 devices with 16 KB pages) must be
# requested on the SDL3 shared target too (NDK r26 does not default to 16 KB).
if(CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a" OR CMAKE_ANDROID_ARCH_ABI STREQUAL "x86_64")
    target_link_options(SDL3-shared PRIVATE
        -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384)
endif()

set(GE_SDL3_JAVA_DIR "${GE_SDL3_ROOT}/android-project/app/src/main/java"
    CACHE PATH "SDL3 Java sources the Android shell adds to its source set")
message(STATUS "Android SDL3: ${GE_SDL3_ROOT} (3.4.18), Java sources ${GE_SDL3_JAVA_DIR}")

set(GE_SDL3_INCLUDE_DIR "${GE_SDL3_ROOT}/include" CACHE PATH "")
