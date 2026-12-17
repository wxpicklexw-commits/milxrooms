#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
ROOT="$(pwd)"
OUT="$ROOT/bin/MILXEngine"
mkdir -p "$ROOT/bin"

command -v g++ >/dev/null 2>&1 || {
  echo "ERROR: GCC (g++) was not found. Open MSYS2 UCRT64 and install the listed packages."
  exit 1
}
command -v pkg-config >/dev/null 2>&1 || {
  echo "ERROR: pkg-config was not found. Install mingw-w64-ucrt-x86_64-pkgconf."
  exit 1
}
for pkg in glfw3 glew; do
  pkg-config --exists "$pkg" || {
    echo "ERROR: Missing $pkg development package."
    exit 1
  }
done

CXXFLAGS=(-std=c++20 -O2 -Wall -Wextra -Wpedantic)
if [[ -n "${MSYSTEM:-}" ]]; then
  CXXFLAGS+=(-DGLEW_STATIC)
fi
LIBS=($(pkg-config --libs glfw3 glew))
if [[ "${OS:-}" == "Windows_NT" || -n "${MSYSTEM:-}" ]]; then
  LIBS+=(-lopengl32 -lgdi32 -luser32)
elif [[ "$(uname -s)" == "Darwin" ]]; then
  LIBS+=(-framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo)
else
  LIBS+=(-lGL -ldl -pthread)
fi

echo "[MILX Engine] Compiling..."
g++ "${CXXFLAGS[@]}" src/main.cpp -o "$OUT" "${LIBS[@]}"
echo "[MILX Engine] Build successful: $OUT"
echo "[MILX Engine] Launching..."
"$OUT"
