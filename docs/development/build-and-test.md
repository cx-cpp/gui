[English](build-and-test.md) | [한국어](build-and-test.ko.md)

[Documentation](../index.md) / Development

# Build and test

Building this repository, running the tests and demos, and the CMake options.
For developers who change gui.

## Contents

- [Build](#build)
- [Tests](#tests)
- [Demos](#demos)
- [Screenshots and headless checks](#screenshots-and-headless-checks)
- [CMake options](#cmake-options)

## Build

```
cmake -S . -B build -G Ninja
cmake --build build
```

| Command | Description |
|---|---|
| `cmake -S . -B build -G Ninja` | Configures the build in `build/` |
| `cmake --build build` | Builds the libraries, the tests and the demos |

Tests and demos are built only when gui is the top-level project.
See [CMake options](#cmake-options).

## Tests

```
./build/cx_gui_test_core
./build/cx_gui_test_gl
ctest --test-dir build
```

| Command | Description |
|---|---|
| `./build/cx_gui_test_core` | Runs the core tests (283 checks) |
| `./build/cx_gui_test_gl` | Runs the OpenGL backend tests (26 checks) |
| `ctest --test-dir build` | Runs both tests |

- `cx_gui_test_gl` creates headless OpenGL 3.3 core and ES 3.0 contexts through EGL. It compares the output with the software renderer pixel by pixel.
- `cx_gui_test_gl` is built only if the EGL and OpenGL headers and libraries are found.

## Demos

```
./build/cx_gui_demo
./build/cx_gui_demo --gl
./build/cx_gui_demo_sdl2
```

| Command | Description |
|---|---|
| `./build/cx_gui_demo` | Runs the demo with SDL3, or with SDL2 if SDL3 is not found |
| `./build/cx_gui_demo --gl` | Draws with the OpenGL backend |
| `./build/cx_gui_demo_sdl2` | Runs the same demo with SDL2. It is built only if both SDL3 and SDL2 are found |

- The demo and the screenshot tool search for a system font. Set `CX_GUI_FONT=/path/to/font.ttf` to choose one. The library itself does not read this variable.
- Saving `examples/theme_custom.css` while the demo runs reloads the styles.

## Screenshots and headless checks

```
mkdir out
./build/cx_gui_screenshot out
SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp
SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp
```

| Command | Description |
|---|---|
| `mkdir out` | Creates the output folder. The tools do not create it |
| `./build/cx_gui_screenshot out` | Writes PNG screenshots to `out/` without opening a window |
| `SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp` | Runs the headless self-test |
| `SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp` | Runs the self-test with the OpenGL backend. It needs Mesa software OpenGL or a similar implementation |

`--script` feeds scripted input to the demo, saves a screenshot to the given file, prints the results of the input checks and exits.

## CMake options

| Option | Default | Description |
|---|---|---|
| `CX_GUI_BUILD_EXAMPLES` | ON for the top-level project, OFF otherwise | Builds the demos and `cx_gui_screenshot` |
| `CX_GUI_BUILD_TESTS` | ON for the top-level project, OFF otherwise | Builds the tests |
| `CX_GUI_BUILD_SDL3` | ON | Builds the SDL3 backend if SDL3 is found |
| `CX_GUI_BUILD_SDL2` | ON | Builds the SDL2 backend if SDL2 is found |
