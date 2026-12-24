#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
printf '%s\0' src/*/*.cpp | xargs -0 -n 1 -P 4 .tools/venv/bin/clang-tidy --quiet -p "$1" --extra-arg=-isysroot --extra-arg="$(xcrun --sdk macosx --show-sdk-path)"
