#!/usr/bin/env bash
set -eu
mkdir -p build
for test in core sample layout; do
  c++ -std=c++17 -Wall -Wextra -O2 tests/$test.cpp -o build/$test
  build/$test
done
c++ -std=c++17 tests/fields.cpp -o build/fields
node --test tests/api.test.js
