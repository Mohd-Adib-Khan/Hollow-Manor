# Hollow Manor — Android APK Guide (Single C++ Codebase)

`android/app/build.gradle` compiles **directly from `../../CMakeLists.txt`** (`src/main.cpp` + `include/*.hpp`).
You **never** duplicate C++ code: any gameplay, weapon, AI, audio, or art change you make in `include/` or `src/` works on both Linux and Android.

## 1. Test Touch Controls Right Now on Linux
```bash
cmake -S . -B /tmp/pz_touch -DHM_TOUCH_PREVIEW=ON
cmake --build /tmp/pz_touch -j
/tmp/pz_touch/DungeonGame
```

## 2. Build the Android `.apk` (requires Android SDK + NDK + SFML 3 Android)
Right now this machine only has `java` (OpenJDK 25) and `adb` (`platform-tools`). To build APKs locally:
1. Install **Android Studio** (or `cmdline-tools`), **SDK Platform 35**, **NDK 27.2**, and **CMake 3.22+**.
2. Build **SFML 3.0.2** for Android (`arm64-v8a`) and set:
   ```bash
   export SFML_ANDROID_DIR=/path/to/sfml-android-install
   ```
3. (Optional) Copy a `.ttf` font into `android/app/src/main/assets/font.ttf`.
4. Build & install:
   ```bash
   cd android
   gradle assembleDebug
   adb install -r app/build/outputs/apk/debug/app-debug.apk
   ```
