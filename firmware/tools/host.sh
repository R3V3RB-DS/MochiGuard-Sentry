#!/usr/bin/env bash
# Runs the whole program on a computer with a script of taps and attacks, and writes pictures of the screen.
# SENTRY_FLAGS=-DSENTRY_DOG=1 makes it the dog version, which needs a build folder of its own.
# Usage: LOVYANGFX=/path/to/LovyanGFX tools/host.sh OUTPUT_FOLDER [WIDTH HEIGHT] < script    (after tools/preview.sh, with the same PREVIEW_BUILD)
set -euo pipefail
cd "$(dirname "$0")/.."
b="${PREVIEW_BUILD:?the folder tools/preview.sh built in}"; mkdir -p "$1"
flags="${SENTRY_FLAGS:-} -O1 -g -w -fsanitize=address,undefined -fno-sanitize-recover=undefined -DLGFX_SDL -I$LOVYANGFX/src -Itest/host $(sdl2-config --cflags)"
mkdir -p "$b/host"
for f in test/host/host.cpp src/{main,yoru,friends,library,around,sweep,player,ui,hero_art,type}.cpp src/core/*.cpp; do
  o="$b/host/$(basename "$f").o"
  [ -f "$o" ] && [ -z "$(find src test/host -name '*.h' -newer "$o" -print -quit)" ] && [ "$o" -nt "$f" ] || echo "g++ -std=c++17 $flags -c $f -o $o"
done | xargs -P "$(nproc)" -I{} sh -c '{}'
g++ -fsanitize=address,undefined "$b"/host/*.o "$b"/*.o $(sdl2-config --libs) -lpthread -o "$b/host/run"
ASAN_OPTIONS=detect_leaks=0 "$b/host/run" "$@"
