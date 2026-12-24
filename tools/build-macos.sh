#!/usr/bin/env bash
# The macOS build, against Homebrew's SDL2.
#
#   bash tools/build-macos.sh            # -> build/macos/sh4-pc
#   bash tools/build-macos.sh --app      # also: build/macos-app/sh4-pc.app and dist/sh4-pc-<version>-macOS-<arch>.zip
#
# Needs a macOS machine with Xcode's command line tools and SDL2 and CMake from Homebrew (brew install sdl2 cmake).
# Without src/recomp/gen/ this is the launcher-only build: Play starts the copy's own SILENT HILL 4.exe through Wine.
# The game renderer uses OpenGL 2.1 compatibility features; macOS only offers OpenGL up to 4.1 core, so the
# recompiled game itself may not run there. See docs/BUILD-MACOS.md.
set -eu
cd "$(dirname "$0")/.." || exit 1
BUILD=build/macos
PREFIX=${SDL2_PREFIX:-}
if [ -z "$PREFIX" ]; then
    PREFIX=$(brew --prefix sdl2 2>/dev/null || true)
fi
if [ -z "$PREFIX" ] || [ ! -f "$PREFIX/include/SDL2/SDL.h" ]; then
    echo "SDL2 was not found: run brew install sdl2 cmake (or set SDL2_PREFIX to SDL2's prefix)"
    exit 1
fi
command -v cmake >/dev/null 2>&1 || { echo "cmake is missing: run brew install cmake"; exit 1; }
cmake -S . -B "$BUILD" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_PREFIX_PATH="$PREFIX"
JOBS=$(sysctl -n hw.ncpu 2>/dev/null || echo 4)
cmake --build "$BUILD" -j "$JOBS"
echo "built $BUILD/sh4-pc"
if [ "${1:-}" = "--app" ]; then
    bash tools/make-macos-app.sh
fi
exit 0
