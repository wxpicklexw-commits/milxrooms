#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
command -v g++ >/dev/null 2>&1 || { echo "g++ is required. Open MSYS2 UCRT64."; exit 1; }
pkg-config --exists glfw3 glew || { echo "Install the UCRT64 GLFW, GLEW and GLM packages."; exit 1; }
mkdir -p dist
g++ -std=c++20 -O2 -Wall -Wextra -Wno-unused-parameter -DGLEW_STATIC -mwindows rebuild/main.cpp -o dist/MILXROOMS.exe $(pkg-config --cflags --libs glfw3 glew) -lopengl32 -lgdi32 -lwinmm -luser32
test -s dist/MILXROOMS.exe
echo "Built dist/MILXROOMS.exe"
