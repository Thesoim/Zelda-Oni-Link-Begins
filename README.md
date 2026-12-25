<p align="center">
  <img src="docs/assets/project-thumbnail.png" alt="The Legend of Zelda: Oni Link Begins — Solarus Edition" width="700">
</p>

<h1 align="center">Zelda: Oni Link Begins — Android Port</h1>

<p align="center">Bring the classic top-down adventure to Android with responsive touch controls, gamepad support, and a carefully preserved 4:3 game view.</p>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-Android-3DDC84?style=flat-square&logo=android&logoColor=white" alt="Android">
  <img src="https://img.shields.io/badge/Engine-SDL2-16395B?style=flat-square" alt="SDL2">
  <img src="https://img.shields.io/badge/ABI-arm64--v8a%20%7C%20armeabi--v7a-4C8A4B?style=flat-square" alt="Supported Android ABIs">
</p>

## The Android port

The game runs in landscape orientation with its original 4:3 proportions. Pixel-art controls sit in the side margins, can be repositioned and resized, and fade away while menus are open. Physical gamepads are supported alongside autosave and in-app crash reports.

English, Russian, and Arabic are available. The app can select a language from the device settings or let players choose it in-game.

## Gameplay gallery

<table>
  <tbody>
    <tr>
      <td width="50%" align="center">
        <img src="docs/assets/gameplay-dungeon.png" alt="Oni Link exploring a green dungeon on Android" width="100%">
        <br><sub>Dungeon exploration</sub>
      </td>
      <td width="50%" align="center">
        <img src="docs/assets/gameplay-controls.png" alt="Gameplay with the Android touch controls displayed around the game view" width="100%">
        <br><sub>Gameplay with touch controls</sub>
      </td>
    </tr>
  </tbody>
</table>

## Touch controls

<table>
  <tbody>
    <tr>
      <td width="50%" align="center">
        <img src="docs/assets/touch-controls.png" alt="Pixel-art Android touch button layout" width="100%">
        <br><sub>Touch button layout</sub>
      </td>
      <td width="50%" align="center">
        <img src="docs/assets/touch-controls.gif" alt="Animated preview of the touch controls" width="100%">
        <br><sub>Animated control preview</sub>
      </td>
    </tr>
  </tbody>
</table>

The controls include a directional pad, action buttons, and quick-access game functions. Their layout is designed to keep the game view clear while playing on a touchscreen.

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
