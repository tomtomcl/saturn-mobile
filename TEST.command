#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
c++ -std=c++17 -O2 -pthread Core/saturn.cpp Core/state.cpp Core/studio.cpp Tests/studio_test.cpp -o "$TMP/test"
"$TMP/test" Resources/Presets "$TMP/export"
unzip -tq "$TMP/Saturn-Jam.zip"
