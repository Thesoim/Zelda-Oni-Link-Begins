cmake_minimum_required(VERSION 3.18)
project(ZeldaOniLink C CXX)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED OFF)

foreach(dep SDL2_image SDL2_mixer)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/deps/${dep}/CMakeLists.txt")
        message(FATAL_ERROR "Missing deps/${dep}. Run: ./gradlew fetchDependencies")
    endif()
endforeach()

# ---------------------------------------------------------------- SDL2 (core)
set(SDL_SHARED ON  CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST   OFF CACHE BOOL "" FORCE)
set(SDL_TESTS  OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/SDL2 SDL2)

# ------------------------------------------------------------------ SDL2_image
# The game only loads PNG files.
set(SDL2IMAGE_VENDORED ON  CACHE BOOL "" FORCE)
set(SDL2IMAGE_BACKEND_STB ON CACHE BOOL "" FORCE)
set(SDL2IMAGE_DEPS_SHARED OFF CACHE BOOL "" FORCE)
set(SDL2IMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDL2IMAGE_INSTALL OFF CACHE BOOL "" FORCE)
set(SDL2IMAGE_PNG ON  CACHE BOOL "" FORCE)
set(SDL2IMAGE_JPG ON  CACHE BOOL "" FORCE)
set(SDL2IMAGE_AVIF OFF CACHE BOOL "" FORCE)
set(SDL2IMAGE_TIF OFF CACHE BOOL "" FORCE)
set(SDL2IMAGE_WEBP OFF CACHE BOOL "" FORCE)
set(SDL2IMAGE_JXL OFF CACHE BOOL "" FORCE)
add_subdirectory(deps/SDL2_image SDL2_image)

# ------------------------------------------------------------------ SDL2_mixer
# All music and sound effects of the game are .ogg files.
set(SDL2MIXER_VENDORED ON CACHE BOOL "" FORCE)
set(SDL2MIXER_DEPS_SHARED OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_INSTALL OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_CMD OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_FLAC OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_MOD OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_MIDI OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_MP3 OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_OPUS OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_GME OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_WAVE ON CACHE BOOL "" FORCE)
set(SDL2MIXER_VORBIS "STB" CACHE STRING "" FORCE)
add_subdirectory(deps/SDL2_mixer SDL2_mixer)

# ---------------------------------------------------------------------- Game
# engine/ holds the Zelda: Oni Link Begins sources (SDL 1.2 original, ported to SDL2:
# see engine/PortSDL.h / PortSDL.cpp). libmain.so is what SDLActivity loads and where it
# looks up SDL_main (glue/android_entry.cpp).
file(GLOB ENGINE_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/engine/*.cpp")
add_library(main SHARED ${ENGINE_SRC} glue/android_entry.cpp glue/crash_handler.cpp)
target_include_directories(main PRIVATE engine)
# -fsigned-char: the game was written for x86 where char is signed (ARM defaults to unsigned)
target_compile_options(main PRIVATE -w -fexceptions -frtti -fsigned-char)
target_link_libraries(main PRIVATE
    SDL2::SDL2 SDL2_image::SDL2_image SDL2_mixer::SDL2_mixer
    android log m)
