#!/usr/bin/env bash
# Tests the detection code on this computer. No board needed.
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
python3 tools/make_words.py --check
python3 tools/make_words.py "$out" > /dev/null
g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
  test/test_core.cpp src/core/*.cpp -o "$out/test"
"$out/test" "$out/words.pak"
