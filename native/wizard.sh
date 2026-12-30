#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
test -x build/llvm/bin/i686-w64-mingw32-clang++ || bash native/arm-toolchain.sh
export PATH="$PWD/build/llvm/bin:$PATH"
echo '1 ICON "app.ico"' >build/wizard.rc
(cd native; i686-w64-mingw32-windres ../build/wizard.rc -O coff -o ../build/wizard.o)
i686-w64-mingw32-clang++ -std=c++20 -Os -static -s -municode -mwindows native/setup.cpp build/wizard.o -o build/Wizard.exe -lole32 -lshell32 -luuid -ldwmapi -lgdi32
