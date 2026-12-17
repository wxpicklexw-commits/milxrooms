# MILX Engine

A new engine is being developed separately from the existing MILXROOMS prototype. The prototype remains untouched on this branch so gameplay and rendering can be migrated deliberately.

## Design goals
- C++20, OpenGL 3.3 core baseline, GLFW, GLEW, GLM.
- No CMake. GCC/MSYS2 UCRT64 is the first supported development toolchain.
- Data-driven projects and assets. Runtime content must not require editing engine source.
- Editor-owned build pipeline: detect a supported compiler, validate dependencies, launch builds, capture diagnostics, and show actionable errors. The engine does not pretend to contain a magical error-free compiler; it manages a real compiler toolchain.
- Modular runtime: platform, renderer, resources, scene, input, audio, physics, animation, scripting/build integration, editor.
- Keep MILXROOMS gameplay, maps, monster behavior, and atmosphere as the first migration target.

## Current milestone
Milestone 0 is a small native application shell proving the toolchain and OpenGL context. It is not yet a finished engine or game. The next milestones are: resource/asset pipeline (glTF + image textures), scene/entity model, renderer/material system, editor UI and build manager, audio/input, physics, animation, and migration of MILXROOMS gameplay.

## Windows build
Open MSYS2 UCRT64, install the packages listed below, then run `bash engine/build.sh`.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-glew mingw-w64-ucrt-x86_64-glm mingw-w64-ucrt-x86_64-pkgconf
```

Linux/macOS can be added to the same direct compiler driver after their dependency checks are validated. No CMake is used.
