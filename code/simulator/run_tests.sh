#!/usr/bin/env bash
# Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
# Builds the simulator and runs every test. Needs a C++ compiler (g++ or clang++).
#   ./run_tests.sh          the full set, a few minutes
#   ./run_tests.sh board    only the tests of the driver code on the pretend circuit board
set -e
failed=0
cd "$(dirname "$0")"
CXX=${CXX:-g++}
FLAGS="-std=c++17 -O2 -Wall -Wextra"
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
BRAIN="../cat_toy/src/brain/*.cpp"

echo "== The driver code, on a pretend circuit board =="
$CXX $FLAGS -Ifake_board board_tests.cpp world.cpp fake_board/fake_board.cpp ../cat_toy/hardware.cpp $BRAIN -o "$OUT/board"
"$OUT/board" "${SCALE:-1}" "${RESULTS:+$OUT/board.md}" || failed=1
if [ "$1" != board ]; then
  echo
  echo "== The brain, in a pretend house =="
  $CXX $FLAGS tests.cpp world.cpp $BRAIN -o "$OUT/house"
  "$OUT/house" "${SCALE:-1}" "${RESULTS:+$OUT/house.md}" || failed=1
fi
if [ -n "$RESULTS" ]; then cat "$OUT"/house.md "$OUT"/board.md > "$RESULTS"; fi
exit $failed
