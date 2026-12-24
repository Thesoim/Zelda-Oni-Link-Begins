<p align="center">
  <img src="docs/assets/oni-link-cover.svg" alt="Zelda: Oni Link Begins — Android port" width="100%">
</p>

<h1 align="center">Zelda: Oni Link Begins — Android Port</h1>

<p align="center">A faithful Android adaptation of the classic top-down adventure, rebuilt for touchscreens while preserving its original 4:3 presentation.</p>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-Android-3DDC84?style=flat-square&logo=android&logoColor=white" alt="Android">
  <img src="https://img.shields.io/badge/Engine-SDL2-16395B?style=flat-square" alt="SDL2">
  <img src="https://img.shields.io/badge/Status-Playable-4C8A4B?style=flat-square" alt="Playable">
</p>

## The adventure, rebuilt for Android

Explore the original Zelda: Oni Link Begins experience on Android with responsive pixel-art touch controls and physical gamepad support. The port keeps the landscape 4:3 game view intact and places controls in the surrounding side margins.

English, Russian, and Arabic are available, with automatic language selection from the device. Touch controls can be repositioned and resized, fade away in menus, and work alongside autosave and in-app crash reports.

## Screenshots

<p align="center">
  <img src="docs/assets/gameplay-controls.png" alt="Gameplay with the Android touch controls displayed around the game view" width="49%">
  <img src="docs/assets/gameplay-dungeon.png" alt="Oni Link exploring a green dungeon on Android" width="49%">
</p>

## Touch controls

<p align="center">
  <img src="docs/assets/touch-controls.png" alt="Pixel-art Android touch button layout" width="46%">
  <img src="docs/assets/touch-controls.gif" alt="Animated preview of the touch controls" width="46%">
</p>

The on-screen layout includes a directional pad, action buttons, and quick-access game controls. Supported physical controllers can be used as well.

## Build

Build the debug APK with Android Studio or with JDK 17, the Android SDK, NDK, and CMake installed. The first build downloads the pinned SDL2_image and SDL2_mixer dependencies.

```bash
./gradlew assembleDebug
```

The APK is created at `app/build/outputs/apk/debug/app-debug.apk`. Builds target `arm64-v8a` and `armeabi-v7a`.

## Project languages

The native game engine and Android app are written in C, C++, and Java. CMake and Gradle configure the build, while Python supports translation tooling and shell scripts support testing.

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-00599C?style=flat-square&logo=cplusplus&logoColor=white" alt="C++">
  <img src="https://img.shields.io/badge/C-A8B9CC?style=flat-square&logo=c&logoColor=white" alt="C">
  <img src="https://img.shields.io/badge/Java-ED8B00?style=flat-square&logo=openjdk&logoColor=white" alt="Java">
  <img src="https://img.shields.io/badge/Python-3776AB?style=flat-square&logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/Shell-4EAA25?style=flat-square&logo=gnubash&logoColor=white" alt="Shell">
</p>

## Credits

The original game was created by the Zelda ROTH team: Vincent Jouillat, Lobaluz, Harvestland, and Raiden. Handheld port data is credited to Tekkenfede. The Android port is by [The Soim](https://t.me/thesoim). SDL2 is distributed under its own license. See [`LicenseOLB.txt`](app/src/main/cpp/engine/LicenseOLB.txt) and the third-party license files included with the source.
