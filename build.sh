#!/bin/sh
# Build the v2 payload with the NDK r27c toolchain (mirrors
# the lab build). Output: build/libsgsuggest_payload.so
set -e
cd "$(dirname "$0")"
NDK=${NDK:-$HOME/workspace/tools/ndk-r27c}
NINJA=${NINJA:-$HOME/workspace/tools/ninja/ninja}
rm -rf build
"$NINJA" --version >/dev/null 2>&1 || NINJA=ninja
cmake -S . -B build -G Ninja \
    -DCMAKE_MAKE_PROGRAM="$NINJA" \
    -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-24 \
    -DCMAKE_BUILD_TYPE=Release \
    -DSG_LAB_VERSION_STR="${SG_VERSION:-5.0.0-lab.2}"
cmake --build build -j 4
ls -la build/libsgsuggest_payload.so
