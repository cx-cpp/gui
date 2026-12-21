[English](README.md) | [한국어](README.ko.md)

# gui

Create and customize UI components using C++ or CSS-like rules.

gui is an immediate-mode GUI library for C++20.

The core produces draw data and does not depend on a window system or a graphics API. SDL and OpenGL backends are included.

## Features

- Immediate-mode API. Widgets are declared every frame, and the library keeps their state.
- Widgets: window with menu bar, popup and tooltip, button, checkbox, radio button, slider, progress bar, header, list box, combo box, tabs, tree, columns and table, color picker, scrollable child region, and single-line and multi-line text input.
- Styles written as CSS-like text or in C++: colors, gradients, shadows, rounded corners and state transitions. CSS files reload when saved.
- Text input with selection, clipboard, undo and redo, word wrap and IME composition display.
- The core outputs `DrawData`, a list of triangles that any renderer can draw.
- Backends: SDL3 and SDL2 for windows and input, OpenGL 3.3 core / ES 3.0 and a software renderer for drawing.

| Dark | Light |
|---|---|
| ![dark](docs/01_dark.png) | ![light](docs/04_light.png) |
| Text selection, list box, multi-line input | Word wrap and undo |
| ![editor](docs/09_editor_select_all.png) | ![wrap](docs/12_notes_wrap_undo.png) |

## Installation

Requirements:

- A C++20 compiler and CMake 3.21 or later.
- SDL3 or SDL2, only for the SDL backends.
- The library is tested with GCC 13 and 14 and Clang 18 and 19 on Linux.

### Git clone

```
git clone https://github.com/cx-cpp/gui external/gui
```

### Git submodule

```
git submodule add https://github.com/cx-cpp/gui external/gui
```

After cloning a project that uses the submodule, run `git submodule update --init`.

### CMake FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui.git
  GIT_TAG main
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(gui)
```

Replace `main` with a commit hash to pin the version.

## Getting Started

### Project structure

```
hello_gui/
  CMakeLists.txt
  main.cpp
  external/gui/
```

`external/gui/` is created by Git clone or Git submodule. FetchContent does not need it.

### CMake configuration

```cmake
cmake_minimum_required(VERSION 3.21)
project(hello_gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/gui)

add_executable(hello_gui main.cpp)
target_link_libraries(hello_gui PRIVATE cx::gui cx::gui_sdl3)
```

- `CMAKE_CXX_STANDARD 20` is required because the library headers use C++20.
- `add_subdirectory(external/gui)` defines the `cx::gui` targets. With FetchContent, use the FetchContent lines from the Installation section instead.
- Link `cx::gui_sdl2` instead of `cx::gui_sdl3` to use SDL2.

### Example

The following example opens a window with one button.

```cpp
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <cx/gui/backend/sdl3.h>
#include <cx/gui/gui.h>

using namespace cx::gui;

int main(int argc, char** argv) {
    const char* font = argc > 1 ? argv[1] : std::getenv("CX_GUI_FONT");
    Window window("hello", 480, 300);
    if (!window.ok()) return 1;

    Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: hello_gui <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(theme::dark());

    sdl::Renderer renderer(window);
    if (!renderer.ok()) return 1;
    {
        sdl::Backend backend(window, renderer);
        int clicks = 0;
        while (!backend.pollEvents(ui).close()) {
            backend.sync(ui);
            ui.newFrame();
            if (ui.begin("Hello")) {
                if (ui.button("Click me")) ++clicks;
                ui.label("Clicked " + std::to_string(clicks) + " times");
                ui.end();
            }
            renderer.fill(11, 12, 15, 255);
            backend.draw(ui);
            renderer.show();
        }
    }
}
```

- `Window window(title, width, height)` creates the window. It starts SDL's video subsystem, and the destructor closes the window.
- `sdl::Renderer renderer(window)` creates the renderer for the window, and `sdl::Backend` takes it directly. Destroy the `Backend` before the renderer, as the inner block does. The renderer and the `Window` close when `main` ends.
- The font path comes from the first argument or from `CX_GUI_FONT`. The library does not include a font.
- `ui.style.addCss(theme::dark())` applies the built-in dark theme. Without a theme, widgets have no background or border.
- `backend.pollEvents(ui)` takes the pending input events and feeds them to the UI. `.close()` is `true` once the user asks to close the window.
- `backend.sync(ui)` sets the display size, the Shift and Ctrl state, the clipboard and the frame time. Call it before `ui.newFrame()`.
- `backend.draw(ui)` draws the UI with SDL_Renderer.

### Build and run

```
cmake -S . -B build
cmake --build build
./build/hello_gui /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf
```

| Command | Description |
|---|---|
| `cmake -S . -B build` | Configures the project.<br>Add `-DCMAKE_PREFIX_PATH=<SDL3 install folder>` if SDL3 is not installed system-wide |
| `cmake --build build` | Builds the program |
| `./build/hello_gui <font>` | Runs the program with a `.ttf` or `.otf` font file |

## Library Components

### Core library

`cx::gui` (`<cx/gui/gui.h>`) contains the widgets, styles, layout, text input and font handling.

It outputs `DrawData` and has no external dependencies. The bundled stb headers are in `third_party/`.

### Platform backends

- `cx::gui_sdl3` (`<cx/gui/backend/sdl3.h>`): window, input, IME, clipboard and cursor through SDL3. It is built only if SDL3 is found.
- `cx::gui_sdl2` (`<cx/gui/backend/sdl2.h>`): the same for SDL2. It is built only if SDL2 is found.

Both backends can also draw with SDL_Renderer.

### Rendering backends

- `cx::gui_gl` (`<cx/gui/backend/opengl.h>`): OpenGL 3.3 core and OpenGL ES 3.0. It does not link against OpenGL; you pass a function loader.
- `cx::gui_software` (`<cx/gui/backend/software.h>`): software renderer on the CPU, used for tests and screenshots.

## Troubleshooting

| Message | Fix |
|---|---|
| `Target "hello_gui" links to: cx::gui_sdl3 ... but the target was not found` | SDL3 was not found, so `cx_gui_sdl3` was skipped.<br>Look for `SDL3 not found: skipping cx_gui_sdl3` in the CMake output.<br>Set `-DCMAKE_PREFIX_PATH=<SDL3 install folder>`.<br>To use SDL2, link `cx::gui_sdl2` instead |
| `usage: hello_gui <font.ttf>` | No font was given.<br>Pass a `.ttf` or `.otf` file as the first argument, or set `CX_GUI_FONT` |
| `defaulted 'operator==' ... only available with '-std=c++20'` | The project is compiled below C++20.<br>Set `CMAKE_CXX_STANDARD` to 20 or higher |

## Documentation

- [Window](docs/window.md): windows, menu bar, popups, tooltips, child regions and scrolling.
- [Layout](docs/layout.md): same line, widths, columns and tables.
- [Widgets](docs/widgets.md): every widget.
- [Usage](docs/usage.md): text input, styles and backends.
- [Limitations](docs/limitations.md): features that are not available.
