#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
v=1.0.4443.33
curl --fail --location --proto '=https' "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/$v/microsoft.web.webview2.$v.nupkg" -o build/sdk.zip
echo 'a570cb0767db31c525040c4f889aa32cedbd71ff92d5fc2e0e98b85f9530d44b  build/sdk.zip' | sha256sum -c -
unzip -op build/sdk.zip build/native/include/WebView2.h >build/WebView2.h
unzip -op build/sdk.zip runtimes/win-x64/native/WebView2Loader.dll >build/WebView2Loader.dll
curl --fail --location --proto '=https' 'https://go.microsoft.com/fwlink/p/?LinkId=2124703' -o build/setup.exe
echo '63e5bf691a7ef836950a28ab98dca63a0572bdadabe15a69588e61cf7f1812a1  build/setup.exe' | sha256sum -c -
echo '#include <eventtoken.h>' >build/EventToken.h
cp -r /usr/include/nlohmann build/
for list in easylist easyprivacy; do
  curl --fail --retry 3 --location --proto "=https" --max-filesize 12000000 "https://easylist.to/easylist/$list.txt" -o "build/$list"
done
curl -fsSL --retry 3 --proto '=https' --max-filesize 10000000 https://easylist-downloads.adblockplus.org/easylistportuguese.txt -o build/portuguese
g++ -std=c++20 -O2 native/test_filters.cpp -o build/filters && build/filters
bash native/wizard.sh
CXX=x86_64-w64-mingw32-g++-posix
x86_64-w64-mingw32-gcc-posix -Os -c native/miniz/miniz.c -o build/mz.o
$CXX -std=c++20 -Os -DNDEBUG -c native/messages.cpp -o build/messages.o
$CXX -std=c++20 -Os -DNDEBUG -Ibuild -c native/main.cpp -o build/main.o
(cd native; node pack.cjs; x86_64-w64-mingw32-windres app.rc -O coff -o ../build/app.o)
$CXX -municode -mwindows -static -s build/main.o build/messages.o build/mz.o build/app.o -o build/Aether.exe -lole32 -loleaut32 -luuid -lshlwapi -ldwmapi -lcrypt32 -lshell32 -lgdi32 -lwinhttp -lbcrypt -lbits
makensis native/installer.nsi
