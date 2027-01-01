#!/usr/bin/env bash
# Tests the detection code on this computer, for the cat and the dog version. No board needed.
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
for dog in "" --dog; do
  python3 tools/make_words.py --check $dog
  python3 tools/make_words.py "$out" $dog > /dev/null
  g++ -std=c++17 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all ${dog:+-DSENTRY_DOG=1} \
    test/test_core.cpp src/core/*.cpp -o "$out/test"
  "$out/test" "$out/words.pak"
done
