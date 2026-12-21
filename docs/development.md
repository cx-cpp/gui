[English](development.md) | [한국어](development.ko.md)

[README](../README.md)

# Development

## Build

```
cmake -S . -B build -G Ninja
cmake --build build
```

- Builds the libraries, the tests and the demos.
- Tests and demos are built only when gui is the top-level project. See the CMake options below.

## Test

```
./build/cx_gui_test_core
./build/cx_gui_test_gl
```

- `cx_gui_test_core` runs the core tests (283 checks).
- `cx_gui_test_gl` runs the OpenGL backend tests (26 checks). It creates headless OpenGL 3.3 core and ES 3.0 contexts through EGL and compares the output with the software renderer pixel by pixel.
- `cx_gui_test_gl` is built only if the EGL and OpenGL headers and libraries are found.
- `ctest --test-dir build` runs both tests.

## Demo

```
./build/cx_gui_demo
./build/cx_gui_demo --gl
./build/cx_gui_demo_sdl2
```

- `cx_gui_demo` uses SDL3, or SDL2 if SDL3 is not found.
- `--gl` draws with the OpenGL backend.
- `cx_gui_demo_sdl2` runs the same demo with SDL2. It is built only when both SDL3 and SDL2 are found.
- Saving `examples/theme_custom.css` while the demo runs reloads the styles.

## Screenshots and headless checks

```
mkdir out
./build/cx_gui_screenshot out
SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp
SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp
```

- Create the output folder first. The tools do not create it.
- `cx_gui_screenshot out` writes PNG screenshots to `out/` without opening a window.
- `--script` runs a headless self-test. It feeds scripted input, saves a screenshot to the given file, prints the results of the input checks and exits.
- The `offscreen` command runs the self-test with the OpenGL backend. It needs Mesa software GL or a similar implementation.

## CMake options

| Option | Default | Description |
|---|---|---|
| `CX_GUI_BUILD_EXAMPLES` | ON for the top-level project, OFF otherwise | Builds the demos and `cx_gui_screenshot` |
| `CX_GUI_BUILD_TESTS` | ON for the top-level project, OFF otherwise | Builds the tests |
| `CX_GUI_BUILD_SDL3` | ON | Builds the SDL3 backend if SDL3 is found |
| `CX_GUI_BUILD_SDL2` | ON | Builds the SDL2 backend if SDL2 is found |

## Source layout

- `include/cx/gui/*.h`, `src/`: the core. It has no platform or GPU dependency.
- `include/cx/gui/backend/*.h`, `backends/`: the `software`, `opengl`, `sdl3` and `sdl2` backends.
- `third_party/`: `stb_truetype.h` and `stb_image_write.h`.
- `examples/`: the demo, the screenshot tool and a sample CSS file.
- `tests/`: the core tests and the OpenGL tests.
- `docs/`: documents and screenshots.

The code is in the namespace `cx::gui`. Macros and CMake options start with `CX_GUI_`.
