#!/usr/bin/env bash
# Cross-compile do RichSong para Windows a partir do Linux (MinGW + Qt para Windows via aqtinstall).
# Requisitos: apt install g++-mingw-w64-x86-64-posix nsis cmake qt6-base-dev (o Qt do sistema é o "host": moc/rcc).
# Uso: ./compilar-linux.sh [pasta-de-trabalho]   → gera <pasta>/dist/RichSong-Instalador.exe
# Obs.: o build MinGW lê a música pelo título da janela do Spotify; o SMTC (posição exata) só existe no build MSVC.
set -euo pipefail
SRC="$(cd "$(dirname "$0")" && pwd)"
W="${1:-$SRC/build-cross}"; mkdir -p "$W"; cd "$W"
QTV="$(qmake6 -query QT_VERSION)"
[ -d aqt ] || { python3 -m venv aqt && aqt/bin/pip -q install aqtinstall; }
[ -d "qtwin/$QTV/mingw_64" ] || aqt/bin/aqt install-qt windows desktop "$QTV" win64_mingw -O qtwin
Q="$W/qtwin/$QTV/mingw_64"
cat > mingw.cmake <<T
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc-posix)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++-posix)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)
set(CMAKE_FIND_ROOT_PATH /usr/x86_64-w64-mingw32 $Q)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
T
cmake -S "$SRC" -B build-win -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$W/mingw.cmake" -DCMAKE_PREFIX_PATH="$Q" \
  -DQT_HOST_PATH=/usr -DQT_HOST_PATH_CMAKE_DIR=/usr/lib/x86_64-linux-gnu/cmake
cmake --build build-win -j"$(nproc)"
D="$W/deploy"; rm -rf "$D"; mkdir -p "$D"/{platforms,styles,tls,imageformats,iconengines,networkinformation}
cp build-win/RichSong.exe "$D/"; x86_64-w64-mingw32-strip "$D/RichSong.exe"
cp "$Q"/bin/Qt6{Core,Gui,Network,Widgets,Svg}.dll "$D/"
cp "$Q/plugins/platforms/qwindows.dll" "$D/platforms/"; cp "$Q"/plugins/styles/*.dll "$D/styles/"
cp "$Q/plugins/tls/qschannelbackend.dll" "$D/tls/"; cp "$Q"/plugins/imageformats/{qico,qsvg}.dll "$D/imageformats/"
cp "$Q/plugins/iconengines/qsvgicon.dll" "$D/iconengines/"; cp "$Q"/plugins/networkinformation/*.dll "$D/networkinformation/"
for f in libgcc_s_seh-1.dll libstdc++-6.dll; do cp "$(x86_64-w64-mingw32-g++-posix -print-file-name=$f)" "$D/"; done
cp /usr/x86_64-w64-mingw32/lib/libwinpthread-1.dll "$D/"
mkdir -p dist
makensis -V2 -DDEPLOY="$D" -DSAIDA="$W/dist/RichSong-Instalador.exe" -DICONE="$SRC/recursos/icone.ico" "$SRC/instalador.nsi"
echo "Pronto: $W/dist/RichSong-Instalador.exe"
