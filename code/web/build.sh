#!/usr/bin/env bash
# Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
# Rebuilds docs/assets/brain.wasm, the toy's real brain for the web page.
# You only need this if you change the program. It uses Zig, because that's one
# small download with a C++ compiler for the web inside:  pip install ziglang
set -e
cd "$(dirname "$0")"
python3 -m ziglang c++ -target wasm32-wasi -mexec-model=reactor -std=c++17 -O2 -fno-exceptions -fno-rtti -s \
  web.cpp ../simulator/world.cpp ../cat_toy/src/brain/*.cpp -o ../../docs/assets/brain.wasm
ls -l ../../docs/assets/brain.wasm
