#!/usr/bin/env bash
set -euo pipefail
mkdir -p build/llvm
curl -fsSL --retry 3 --proto '=https' https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/llvm-mingw-20261215-ucrt-ubuntu-22.04-x86_64.tar.xz -o build/llvm.tar.xz
echo '7f4e94c4c3a22644d55d161c15c3c0cb4aae2373a83af87e460bb8c0af7058be  build/llvm.tar.xz'|sha256sum -c -
tar xJf build/llvm.tar.xz --strip-components=1 -C build/llvm
