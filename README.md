# Hollow Manor

2D haunted-house stealth-horror & tactical co-op game built in **C++20 + SFML 3.0.2** — single codebase targeting both **Linux Desktop** and **Android APK**.

## Download Android APK
Grab the latest `app-debug.apk` directly from the [GitHub Releases](https://github.com/Mohd-Adib-Khan/Hollow-Manor/releases/latest) page.

To publish a new APK release automatically via GitHub Actions:
```bash
git tag v1.0.0
git push origin v1.0.0
```

## Features
- **Stealth & Lighting:** Raycasted enemy vision cones, dynamic lightmap (`sf::RenderTexture`), shadow light-gem (`SHADOW` / `DIM` / `LIT`), shootable lamps/candles to create darkness.
- **Dead Bodies & Alarms:** Enemies spotting a corpse sprint to pull physical **Alarm Switches** (intercept them or press `E` to turn alarms off). Carry (`E`) and stash bodies in **Shadow Closets** (`+15G`) or deep shadow (`+10G`).
- **Weapons & Armory (`[B]`):** Scarce ammo, realistic FMJ bullets with volumetric trails & shell casings, color-coded aim guide with distance falloff, **Silenced .38**, **Dart Rifle**, **Coach Shotgun**, **Phantom SMG**, **Frag Bombs (`G`)**, and **Knife** (`1x` front slash, `4.5x` backstab!).
- **2-Player Co-Op (UDP `54000`):** Laptop ↔ Phone & Phone ↔ Phone, deterministic `MAP #` + `runId`, client-side movement prediction, live `PING ms`, shared minimap fog-of-war, synced pickups/shrines/SFX, per-player XP & Level-Up popups.
- **Android APK:** Mini Militia–style floating twin-stick controls + custom app icons + single C++ source shared with Linux.

## Controls (PC)
- `WASD` / Arrows: Move · `Mouse`: Aim · `C`/`Ctrl`: Sneak · `Shift`: Dash
- `LMB`/`Space`/`J`: Fire Gun (shoot lamps & detonate bombs!)
- `RMB`/`K`/`X`: Knife (`4.5x` from behind)
- `G`: Throw Bomb · `E`: Carry/Stash Body, Alarm OFF, Chest, Shrine
- `Q`: Health Tonic · `F`: Soul Nova · `B`: Armory · `1–4`/`Tab`: Swap Gun
- `P`/`Esc`: Pause / Main Menu · `M`: Mute

## Build & Run (Linux)
```bash
sudo apt install cmake g++ libsfml-dev
cmake -S . -B build
cmake --build build -j
./build/DungeonGame
```

## Automated Tests & Release Gate
```bash
./scripts/release_check.sh
```
Runs ASan + UBSan regression tests (`tests/test_hollow_manor.cpp`), Linux desktop build, touch-preview build (`-DHM_TOUCH_PREVIEW=ON`), and Android APK bundle verification.

## Android APK
See [android/README.md](android/README.md). After installing SDK/NDK/SFML 3 Android:
```bash
./android/build_apk.sh
adb install -r android/app/build/outputs/apk/debug/app-debug.apk
```

## Playing Co-Op Over the Internet
- **Same Wi-Fi / Hotspot:** Enter the IP shown on `HOST CO-OP`.
- **Internet:** Install free **Tailscale** on both devices and enter Host's `100.x.x.x` IP (or forward UDP port `54000` on the Host router).

## Parallel Development Workflow
```bash
git checkout -b feat/my-feature
# edit include/ or src/, then run:
ctest --test-dir build --output-on-failure
git add -A && git commit -m "Describe change"
git push -u origin feat/my-feature
# open a Pull Request on GitHub
```
