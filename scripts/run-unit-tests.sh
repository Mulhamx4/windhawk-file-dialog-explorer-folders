#!/usr/bin/env bash
# Builds and runs tests/unit_tests.cpp. Needs a native Windows g++ (MinGW),
# for example MSYS2 UCRT64: pacman -S mingw-w64-ucrt-x86_64-gcc
set -euo pipefail
cd "$(dirname "$0")/.."
MOD=mods/file-dialog-explorer-folders.wh.cpp
LIBS=$(sed -n 's|^// @compilerOptions *||p' "$MOD" | tr -d '\r')
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
# shellcheck disable=SC2086
g++ -std=c++20 -Wall -Wextra -Werror -Wno-unused-parameter -Wno-missing-field-initializers -Wno-unused-function \
    -DUNICODE -D_UNICODE -include tests/test_stub.h \
    tests/unit_tests.cpp -o "$OUT/unit_tests.exe" $LIBS
"$OUT/unit_tests.exe"
