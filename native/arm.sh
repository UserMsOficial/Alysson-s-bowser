#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
test -x build/llvm/bin/aarch64-w64-mingw32-clang++ || bash native/arm-toolchain.sh
mkdir -p build/arm64
unzip -op build/sdk.zip runtimes/win-arm64/native/WebView2Loader.dll >build/arm64/WebView2Loader.dll
export PATH="$PWD/build/llvm/bin:$PATH"
cc=aarch64-w64-mingw32
$cc-clang -Os -c native/miniz/miniz.c -o build/arm64/mz.o
$cc-clang++ -std=c++20 -Os -c native/messages.cpp -o build/arm64/messages.o
$cc-clang++ -std=c++20 -Wno-unqualified-std-cast-call -Os -DNDEBUG -Ibuild -c native/main.cpp -o build/arm64/main.o
(cd native; $cc-windres app.rc -O coff -o ../build/arm64/app.o)
$cc-clang++ -municode -mwindows -static -s build/arm64/{main,messages,mz,app}.o -o build/Aether_ARM64.exe -lole32 -loleaut32 -luuid -lshlwapi -ldwmapi -lcrypt32 -lshell32 -lgdi32 -lwinhttp -lbcrypt -lbits
test -f build/Wizard.exe || bash native/wizard.sh
makensis -DARM_BUILD native/installer.nsi
