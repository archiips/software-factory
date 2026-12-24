#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
.tools/venv/bin/clang-tidy -p "$1" --extra-arg=-isysroot --extra-arg="$(xcrun --sdk macosx --show-sdk-path)" src/*/*.cpp
