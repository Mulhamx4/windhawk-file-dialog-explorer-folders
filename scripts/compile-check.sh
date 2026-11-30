#!/usr/bin/env bash
# Compile check for the mod outside Windhawk, with MinGW-w64 (x64 and x86).
# Windhawk's own API is replaced by declarations in windhawk_stub.h, so this
# only proves the code compiles and links; it does not run the mod.
#
#   sudo apt-get install -y g++-mingw-w64-x86-64 g++-mingw-w64-i686
#   ./scripts/compile-check.sh
set -euo pipefail
cd "$(dirname "$0")/.."
MOD=mods/file-dialog-explorer-folders.wh.cpp
LIBS=$(sed -n 's|^// @compilerOptions *||p' "$MOD")
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

cat > "$OUT/stubs.cpp" <<'STUBS'
#include <windows.h>
int Wh_GetIntSetting(PCWSTR, ...) { return 0; }
PCWSTR Wh_GetStringSetting(PCWSTR, ...) { return L""; }
void Wh_FreeStringSetting(PCWSTR) {}
size_t Wh_GetStringValue(PCWSTR, PWSTR b, size_t) { b[0] = 0; return 0; }
BOOL Wh_SetStringValue(PCWSTR, PCWSTR) { return TRUE; }
STUBS

for CXX in x86_64-w64-mingw32-g++ i686-w64-mingw32-g++; do
  echo "== $CXX"
  $CXX -std=c++20 -Wall -Wextra -Werror -Wno-unused-parameter -Wno-missing-field-initializers \
       -DUNICODE -D_UNICODE -include scripts/windhawk_stub.h \
       -shared -static-libgcc -static-libstdc++ \
       -x c++ "$MOD" -x c++ "$OUT/stubs.cpp" -o "$OUT/mod.dll" $LIBS
  echo "OK"
done
