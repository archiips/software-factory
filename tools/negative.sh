#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp -R CMakeLists.txt CMakePresets.json src tests tools "$tmp/"
cd "$tmp"
cp CMakeLists.txt original.cmake
sed -i '' '/^if(NOT DESKTOP)/i\
target_link_libraries(domain PRIVATE Qt6::Core)
' CMakeLists.txt
if cmake --preset core > guard.log 2>&1; then exit 1; fi
grep 'Forbidden dependency in domain' guard.log
cp original.cmake CMakeLists.txt
cmake --preset core >/dev/null
printf 'QString leak() { return "Codex"; }\n' >> src/application/crew.cpp
if cmake --preset core > guard.log 2>&1; then exit 1; fi
grep 'Provider named in' guard.log
sed -i '' '$d' src/application/crew.cpp
cmake --preset core >/dev/null
cmake --build --preset core >/dev/null
ctest --preset core
cp src/policy/policy.cpp original
sed -i '' 's/if (!subject_current)/if (!subject_current \&\& !required)/' src/policy/policy.cpp
cmake --build --preset core >/dev/null
if ctest --preset core -R verdict > mutation.log 2>&1; then exit 1; fi
grep 'prior failure belongs to old change' mutation.log
cp original src/policy/policy.cpp
cmake --build --preset core >/dev/null
ctest --preset core
