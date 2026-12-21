English | [한국어](development.ko.md)

[← README](../README.md)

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
| `./build/cx_gui_test_core` | Core tests (283 checks) |
| `./build/cx_gui_test_gl` | OpenGL backend tests (26 checks).<br>Creates headless GL 3.3 core and ES 3.0 contexts through EGL and compares the output with the CPU rasteriser pixel by pixel |
| `./build/cx_gui_screenshot out` | Writes PNG screenshots to `out/` without a window |
| `./build/cx_gui_demo` | Window demo.<br>Uses SDL3, or SDL2 if SDL3 is not found.<br>Saving `examples/theme_custom.css` reloads the styles live |
| `./build/cx_gui_demo_sdl2` | The same demo on SDL2.<br>Built only when both SDL3 and SDL2 are found |
| `./build/cx_gui_demo --gl` | The same demo drawn by the OpenGL backend |
| `SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp` | Checks the event path on a machine without a display |
| `SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp` | The same check through the GL path.<br>Needs Mesa software GL or similar |

## CMake options

| Option | Default | Description |
|---|---|---|
| `CX_GUI_BUILD_EXAMPLES` | ON for the top-level project, OFF otherwise | Builds the demos and `cx_gui_screenshot` |
| `CX_GUI_BUILD_TESTS` | ON for the top-level project, OFF otherwise | Builds the tests |
| `CX_GUI_BUILD_SDL3` | ON | Builds the SDL3 backend if SDL3 is found |
| `CX_GUI_BUILD_SDL2` | ON | Builds the SDL2 backend if SDL2 is found |

All macros and CMake options use the `CX_GUI_` prefix, and the code lives in the namespace `cx::gui`.

## Source layout

| Path | Description |
|---|---|
| `include/cx/gui/*.h`, `src/` | Core with no platform or GPU dependency: types, font (stb_truetype), draw (triangle list), style, context |
| `include/cx/gui/backend/*.h`, `backends/` | `software` (CPU rasteriser to PNG), `opengl` (GL 3.3 core / ES 3.0), `sdl3` and `sdl2` (window, input, IME, clipboard, cursors) |
| `third_party/` | `stb_truetype.h`, `stb_image_write.h` |
| `examples/` | Demo, screenshot tool, sample CSS |
| `tests/` | Core tests and OpenGL tests |
| `docs/` | Documents and screenshots |

- The only output of the core is `DrawData`: vertex-coloured triangles and one atlas texture.
- To integrate the library into a game engine, draw the `DrawData` with the engine's renderer and fill in `io`.
- `ui.wantCaptureMouse()` tells whether the UI is using the mouse.
