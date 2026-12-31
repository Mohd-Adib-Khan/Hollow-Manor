#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
echo "=== 1/4: Automated Regression Tests (ASan + UBSan + -O2) ==="
cmake -S "$ROOT" -B /tmp/pz_test -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build /tmp/pz_test --target hm_tests -j
ctest --test-dir /tmp/pz_test --output-on-failure

echo "=== 2/4: Linux Desktop Build ==="
cmake -S "$ROOT" -B /tmp/pz_build
cmake --build /tmp/pz_build -j

echo "=== 3/4: Desktop Touch-Preview Build ==="
cmake -S "$ROOT" -B /tmp/pz_touch -DHM_TOUCH_PREVIEW=ON
cmake --build /tmp/pz_touch -j

echo "=== 4/4: Android APK Build & Bundle Verification ==="
"$ROOT/android/build_apk.sh"
APK="$ROOT/android/app/build/outputs/apk/debug/app-debug.apk"
APK_LIST="$(unzip -Z1 "$APK")"
for item in \
    "lib/arm64-v8a/libdungeongame.so" \
    "lib/arm64-v8a/libsfml-graphics.so" \
    "lib/arm64-v8a/libsfml-window.so" \
    "lib/arm64-v8a/libsfml-system.so" \
    "lib/arm64-v8a/libsfml-audio.so" \
    "lib/arm64-v8a/libsfml-network.so" \
    "assets/font.ttf" \
    "res/mipmap-xxxhdpi-v4/ic_launcher.png"; do
    printf '%s\n' "$APK_LIST" | grep -Fxq "$item" || { echo "[FAIL] Missing $item in APK"; exit 1; }
done

echo "[RELEASE GATE PASSED] All tests, desktop, touch-preview, and APK verified!"
