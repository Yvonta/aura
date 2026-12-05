#!/usr/bin/env bash
set -euo pipefail

PROJECT_ROOT="."
APK_PATH="$PROJECT_ROOT/app/build/outputs/apk/debug/app-debug.apk"
PACKAGE_NAME="com.yvonta.aura"
ACTIVITY_NAME=".MainActivity"

cd "$PROJECT_ROOT"

# Synchroniseer eventuele wijzigingen uit de hoofd-CMakeLists.txt naar de Android C++ map
if [ -f "$PROJECT_ROOT/CMakeLists.txt" ]; then
    cp "$PROJECT_ROOT/CMakeLists.txt" "$PROJECT_ROOT/app/src/main/cpp/CMakeLists.txt"
fi

echo "==> Debug APK bouwen..."
./gradlew :app:assembleDebug

if [ ! -f "$APK_PATH" ]; then
    echo "Fout: APK niet gevonden op $APK_PATH" >&2
    exit 1
fi

echo "==> Controleren op verbonden Android-apparaat..."
adb wait-for-device

echo "==> APK installeren op apparaat..."
adb install -r "$APK_PATH"

echo "==> Logcat wissen en app starten ($PACKAGE_NAME)..."
adb logcat -c
adb shell am start -n "$PACKAGE_NAME/$ACTIVITY_NAME"

echo "==> Volgen van logs (Ctrl+C om te stoppen)..."
adb logcat -v time | grep -iE "personaclient|yvonta|raylib|curl|lws|nativeactivity|androidruntime|fatal|libc|signal"
