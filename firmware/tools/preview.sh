#!/usr/bin/env bash
# Draws MochiGuard's screens to PNG files without a board.
# Usage: LOVYANGFX=/path/to/LovyanGFX tools/preview.sh OUTPUT_FOLDER   (needs libsdl2-dev)
set -euo pipefail
cd "$(dirname "$0")/.."
out="${1:?output folder}"
mkdir -p "$out"
b="${PREVIEW_BUILD:-$(mktemp -d)}"; mkdir -p "$b"
L="$LOVYANGFX/src"
flags="-O1 -w -DLGFX_SDL -I$L $(sdl2-config --cflags)"
for f in $(cd "$L" && find lgfx -name '*.c' -o -name '*.cpp' | grep -v -E 'efont|IPA|M5HDMI|GSLx') lgfx/Fonts/efont/lgfx_efont_{ja,cn,kr,tw}.c lgfx/Fonts/IPA/lgfx_font_japan.c; do
  o="$b/$(echo "$f" | tr / _).o"
  [ -f "$o" ] && continue
  case "$f" in *.c) echo "gcc $flags -c $L/$f -o $o";; *) echo "g++ -std=c++17 $flags -c $L/$f -o $o";; esac
done | xargs -P "$(nproc)" -I{} sh -c '{}'
g++ -std=c++17 $flags -Wall test/preview.cpp src/ui.cpp src/hero_art.cpp src/type.cpp src/core/*.cpp "$b"/*.o $(sdl2-config --libs) -lpthread -o "$b/preview"
"$b/preview" "$out"
