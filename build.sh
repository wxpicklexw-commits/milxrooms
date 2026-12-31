#!/usr/bin/env bash
# Build MILXROOMS. The game is a GUI app, so no terminal window opens.
# The link is static, so the .exe needs no extra DLLs.
set -e
cd "$(dirname "$0")"
echo "======================================"
echo " MILXROOMS 1.0.0"
echo " GCC / MinGW-w64 direct build"
echo "======================================"
command -v g++ >/dev/null 2>&1 || { echo "ERROR: g++ not found. Open MSYS2 UCRT64."; exit 1; }
# Native GCC needs a Windows temp path; /tmp from Git Bash is not one, and the
# linker then fails with "Cannot create temporary file in C:\WINDOWS".
if command -v cygpath >/dev/null 2>&1; then
  export TMP="$(cygpath -w /tmp)"
  export TEMP="$TMP"
fi
for pkg in glfw3 glew; do
  pkg-config --exists "$pkg" || { echo "ERROR: pkg-config cannot find $pkg. Install the UCRT64 $pkg package."; exit 1; }
done

SRC="src/main.cpp"
OUT="MILXROOMS.exe"
SELFTEST_OUT="MILXROOMS_selftest.exe"
CFLAGS="-std=c++20 -O2 -Wall -Wextra -Wno-unused-parameter -DGLEW_STATIC"
LIBS="$(pkg-config --libs --static glfw3 glew) -lopengl32 -lgdi32 -lwinmm -luser32"
DLLS="libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll glfw3.dll glew32.dll"
GAME_STATIC=0

build_game() {
  # Windows GUI subsystem: double-clicking the exe opens no terminal window.
  if g++ $CFLAGS -mwindows -static -static-libgcc -static-libstdc++ "$SRC" -o "$OUT" $LIBS 2>/dev/null; then
    echo "Linked statically: $OUT runs alone."
    GAME_STATIC=1
    rm -f $DLLS
  else
    echo "Static link failed. Building with DLLs beside the exe..."
    g++ $CFLAGS -mwindows "$SRC" -o "$OUT" $(pkg-config --libs glfw3 glew) -lopengl32 -lgdi32 -lwinmm -luser32
    for dll in $DLLS; do
      cp -f "/c/msys64/ucrt64/bin/$dll" . 2>/dev/null || true
    done
  fi
}

build_selftest() {
  # Console subsystem: the self-test needs to print its checks.
  if g++ $CFLAGS -mconsole -static -static-libgcc -static-libstdc++ "$SRC" -o "$SELFTEST_OUT" $LIBS 2>/dev/null; then
    echo "Linked statically: $SELFTEST_OUT"
  else
    g++ $CFLAGS -mconsole "$SRC" -o "$SELFTEST_OUT" $(pkg-config --libs glfw3 glew) -lopengl32 -lgdi32 -lwinmm -luser32
    for dll in $DLLS; do
      cp -f "/c/msys64/ucrt64/bin/$dll" . 2>/dev/null || true
    done
  fi
}

build_game

echo
echo "BUILD SUCCESSFUL: $OUT"
if command -v objdump >/dev/null 2>&1; then
  echo "Imported DLLs:"
  objdump -p "$OUT" | grep "DLL Name" | sed 's/.*DLL Name: /  /'
fi

if [ "${1:-}" = "--selftest" ] || [ "${1:-}" = "-s" ]; then
  echo "Building console self-test..."
  build_selftest
  echo "Running headless self-test..."
  set +e
  ./"$SELFTEST_OUT" --selftest
  STATUS=$?
  set -e
  rm -f "$SELFTEST_OUT"
  if [ "$GAME_STATIC" = "1" ]; then rm -f $DLLS; fi
  exit $STATUS
fi

if [ "${1:-}" = "--installer" ]; then
  command -v makensis >/dev/null 2>&1 || { echo "ERROR: makensis not found. Install mingw-w64-ucrt-x86_64-nsis."; exit 1; }
  mkdir -p dist
  echo "Building installer..."
  makensis installer/MILXROOMS.nsi
  echo "INSTALLER: dist/MILXROOMS_Setup_1.0.0.exe"
  exit 0
fi

if [ "${1:-}" = "--ci" ]; then
  mkdir -p dist
  cp -f "$OUT" dist/MILXROOMS.exe
  if [ "$GAME_STATIC" != "1" ]; then
    for dll in $DLLS; do
      if [ -f "$dll" ]; then cp -f "$dll" dist/; fi
    done
  fi
  if [ -d assets ]; then cp -R assets dist/assets; fi
  test -s dist/MILXROOMS.exe
  echo "CI_PACKAGE=dist/MILXROOMS.exe"
  exit 0
fi

echo "Launching..."
if command -v cmd >/dev/null 2>&1; then
  cmd //c start "" "$OUT"
else
  ./"$OUT" &
fi
