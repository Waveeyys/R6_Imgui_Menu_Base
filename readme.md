# R6 Menu UI Recreation

A standalone Dear ImGui menu shell recreating the UI layout from the reference screenshots.
It does not hook, read memory, or interact with any game.

## Build
Requires CMake, a C++17 compiler, GLFW, and OpenGL.

```bash
cmake -S . -B build
cmake --build build