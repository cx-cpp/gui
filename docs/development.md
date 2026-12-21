[English](development.md) | [한국어](development.ko.md)

[README](../README.md)

# Development

## Build and test

```
cmake -S . -B build -G Ninja
cmake --build build
./build/cx_gui_test_core
./build/cx_gui_test_gl
./build/cx_gui_screenshot out
./build/cx_gui_demo
./build/cx_gui_demo_sdl2
./build/cx_gui_demo --gl
SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp
SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp
```

| Command | Description |
|---|---|
| `cmake -S . -B build -G Ninja` | Configures the project |
| `cmake --build build` | Builds the libraries, tests and demos |
| `./build/cx_gui_test_core` | Runs the core tests (283 checks) |
| `./build/cx_gui_test_gl` | Runs the OpenGL backend tests (26 checks).<br>It creates headless GL 3.3 core and ES 3.0 contexts through EGL and compares the output with the software renderer pixel by pixel |
| `./build/cx_gui_screenshot out` | Writes PNG screenshots to `out/` without a window |
| `./build/cx_gui_demo` | Runs the window demo with SDL3, or with SDL2 if SDL3 is not found.<br>Saving `examples/theme_custom.css` reloads the styles |
| `./build/cx_gui_demo_sdl2` | Runs the same demo with SDL2.<br>It is built only when both SDL3 and SDL2 are found |
| `./build/cx_gui_demo --gl` | Runs the demo with the OpenGL backend |
| `SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp` | Checks the event path on a machine without a display |
| `SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp` | Does the same check with the OpenGL backend.<br>It needs Mesa software GL or similar |

## CMake options

| Option | Default | Description |
|---|---|---|
| `CX_GUI_BUILD_EXAMPLES` | ON for the top-level project, OFF otherwise | Builds the demos and `cx_gui_screenshot` |
| `CX_GUI_BUILD_TESTS` | ON for the top-level project, OFF otherwise | Builds the tests |
| `CX_GUI_BUILD_SDL3` | ON | Builds the SDL3 backend if SDL3 is found |
| `CX_GUI_BUILD_SDL2` | ON | Builds the SDL2 backend if SDL2 is found |

The code is in the namespace `cx::gui`. Macros and CMake options start with `CX_GUI_`.

## Source layout

- `include/cx/gui/*.h`, `src/`: the core. It has no platform or GPU dependency and contains types, fonts (stb_truetype), draw data, styles and the context.
- `include/cx/gui/backend/*.h`, `backends/`: the backends `software`, `opengl`, `sdl3` and `sdl2`.
- `third_party/`: `stb_truetype.h` and `stb_image_write.h`.
- `examples/`: the demo, the screenshot tool and a sample CSS file.
- `tests/`: the core tests and the OpenGL tests.
- `docs/`: documents and screenshots.
