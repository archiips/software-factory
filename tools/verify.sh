#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
for preset in core dev asan tsan; do
  cmake --preset "$preset"
  cmake --build --preset "$preset"
  ctest --preset "$preset"
done
cmake --build --preset format
cmake --build --preset tidy
cmake --build --preset qml
bash tools/negative.sh
grep -nE '//|/\*' src/*/*.{hpp,cpp,qml} tests/*.cpp tests/qml/*.qml || test "$?" = 1
