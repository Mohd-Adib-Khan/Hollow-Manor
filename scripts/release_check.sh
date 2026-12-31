#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="$ROOT/build"
mkdir -p "$BUILD_DIR"

echo "=== 1/4: Automated Regression Tests (ASan + UBSan + -O2) ==="
cmake -S "$ROOT" -B "$BUILD_DIR/tests" -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build "$BUILD_DIR/tests" --target hm_tests -j
ctest --test-dir "$BUILD_DIR/tests" --output-on-failure

echo "=== 2/4: Linux Desktop Build ==="
cmake -S "$ROOT" -B "$BUILD_DIR/desktop"
cmake --build "$BUILD_DIR/desktop" -j
cp -f "$BUILD_DIR/desktop/DungeonGame" "$BUILD_DIR/DungeonGame"

echo "=== 3/4: Desktop Touch-Preview Build ==="
cmake -S "$ROOT" -B "$BUILD_DIR/touch" -DHM_TOUCH_PREVIEW=ON
cmake --build "$BUILD_DIR/touch" -j

echo "=== 4/4: Android APK Build & Bundle Verification ==="
"$ROOT/android/build_apk.sh"
APK="$ROOT/android/app/build/outputs/apk/debug/app-debug.apk"
cp -f "$APK" "$BUILD_DIR/HollowManor-arm64.apk"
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

# Track update build count; prompt/notify for GitHub Release every 10th verified build
COUNT_FILE="$ROOT/scripts/build_count.txt"
BUILD_NUM=0
if [[ -f "$COUNT_FILE" ]]; then
    BUILD_NUM="$(cat "$COUNT_FILE" | tr -d '[:space:]')"
fi
BUILD_NUM=$((BUILD_NUM + 1))
printf '%s\n' "$BUILD_NUM" > "$COUNT_FILE"
echo "[UPDATE BUILD #$BUILD_NUM] ($((10 - (BUILD_NUM % 10))) builds until next scheduled GitHub Release)"
if (( BUILD_NUM % 10 == 0 )); then
    REL_TAG="v1.$((BUILD_NUM / 10)).0"
    echo "[MILESTONE] Build #$BUILD_NUM reached! Ready to publish GitHub Release $REL_TAG."
    if [[ "${AUTO_GITHUB_RELEASE:-0}" == "1" ]]; then
        git -C "$ROOT" add -A
        git -C "$ROOT" commit -m "Milestone build #$BUILD_NUM ($REL_TAG)" || true
        git -C "$ROOT" tag -f "$REL_TAG"
        git -C "$ROOT" push origin main "$REL_TAG"
    else
        echo "Run: AUTO_GITHUB_RELEASE=1 ./scripts/release_check.sh  (or git tag $REL_TAG && git push origin main $REL_TAG)"
    fi
fi
