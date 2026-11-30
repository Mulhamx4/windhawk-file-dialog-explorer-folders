#!/usr/bin/env bash
# Compile check for the mod outside Windhawk (x64 and x86).
# Windhawk's own API is replaced by declarations in windhawk_stub.h, so this
# only proves the code compiles and links; it does not run the mod.
#
# MinGW-w64 g++ (default):
#   sudo apt-get install -y g++-mingw-w64-x86-64 g++-mingw-w64-i686
#   ./scripts/compile-check.sh
#
# llvm-mingw Clang, the compiler Windhawk itself uses:
#   CXX_LIST="x86_64-w64-mingw32-clang++ i686-w64-mingw32-clang++" \
#   CXX_STD=c++23 LDFLAGS_EXTRA=-static ./scripts/compile-check.sh
set -euo pipefail
cd "$(dirname "$0")/.."
MOD=mods/file-dialog-explorer-folders.wh.cpp
LIBS=$(sed -n 's|^// @compilerOptions *||p' "$MOD" | tr -d '\r')
CXX_LIST=${CXX_LIST:-"x86_64-w64-mingw32-g++ i686-w64-mingw32-g++"}
CXX_STD=${CXX_STD:-c++20}
LDFLAGS_EXTRA=${LDFLAGS_EXTRA:-"-static-libgcc -static-libstdc++"}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

cat > "$OUT/stubs.cpp" <<'STUBS'
#include <windows.h>
int Wh_GetIntSetting(PCWSTR, ...) { return 0; }
PCWSTR Wh_GetStringSetting(PCWSTR, ...) { return L""; }
void Wh_FreeStringSetting(PCWSTR) {}
size_t Wh_GetStringValue(PCWSTR, PWSTR b, size_t) { b[0] = 0; return 0; }
BOOL Wh_SetStringValue(PCWSTR, PCWSTR) { return TRUE; }
int Wh_GetIntValue(PCWSTR, int d) { return d; }
BOOL Wh_SetIntValue(PCWSTR, int) { return TRUE; }
BOOL Wh_SetFunctionHook(void*, void*, void**) { return TRUE; }
BOOL Wh_DeleteValue(PCWSTR) { return TRUE; }
STUBS

for CXX in $CXX_LIST; do
  echo "== $CXX ($CXX_STD)"
  # shellcheck disable=SC2086
  $CXX -std="$CXX_STD" -Wall -Wextra -Werror -Wno-unused-parameter -Wno-missing-field-initializers \
       -DUNICODE -D_UNICODE -include scripts/windhawk_stub.h \
       -shared $LDFLAGS_EXTRA \
       -x c++ "$MOD" -x c++ "$OUT/stubs.cpp" -o "$OUT/mod.dll" $LIBS
  echo "OK"
done
