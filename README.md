# F3D

An object-oriented 3D engine in C++17 and OpenGL 4.6.

- Resources (models, meshes, materials, textures) load in the background and are shared through handles
- PBR and unlit materials, several of them in one draw call
- An ECS describes the scene, everything is drawn instanced
- Shadows for directional, spot and point lights, order-independent transparency, tonemapping

## Build

Requires CMake 3.16 and a driver with OpenGL 4.6 and `GL_ARB_bindless_texture`. macOS is not supported.
GLFW is downloaded if it is not installed. Works with GCC on Linux and MinGW on Windows.

```sh
cmake -S . -B build
cmake --build build -j
./build/F3D                                   # example, see src/main.cpp
ctest --test-dir build --output-on-failure
```

Controls of the example: hold the right mouse button to look around, W A S D to move, Q and E for down and up,
Tab to switch between flying and orbiting.

Without a GPU the tests also run on Mesa's software renderer:

```sh
cmake -S . -B build -DF3D_TESTS_USE_EGL=ON && cmake --build build -j
GALLIUM_DRIVER=zink LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a ctest --test-dir build --output-on-failure
```

Tests that need OpenGL are skipped if there is no suitable context. Set `F3D_TEST_IMAGE_DIRECTORY` to save the images
that `test_rendering` checks.

## Structure

Each layer only knows the ones below it.

| Folder in `src` | Content |
| --- | --- |
| `rendering` | `MasterRenderer` and the renderers of the single passes |
| `components`, `lighting`, `camera` | ECS components |
| `resources`, `material` | Loading and sharing of files, materials and their GPU buffers |
| `shader` | One class per shader and the GLSL files |
| `gldata` | Owns all OpenGL objects, the only place that calls `gl*` |
| `ecs`, `math`, `logging`, `core` | Foundation |

See [docs/code-guidelines.md](docs/code-guidelines.md) before changing something.
