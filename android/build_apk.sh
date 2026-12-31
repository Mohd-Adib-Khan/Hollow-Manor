#!/usr/bin/env bash
set -euo pipefail
export JAVA_HOME="$HOME/Android/toolchain/jdk17"
export ANDROID_HOME="$HOME/Android/Sdk"
"$HOME/Android/toolchain/gradle/gradle-8.10.2/bin/gradle" -p "$(dirname "$0")" assembleDebug --no-daemon
echo "APK ready: $(dirname "$0")/app/build/outputs/apk/debug/app-debug.apk"
