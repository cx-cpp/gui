English | [한국어](README.ko.md)

# gui

A C++20 GUI library with no runtime dependencies.

The design of every widget can be changed with CSS-like rules or from C++.

```cpp
ui.newFrame();
ui.begin("Settings");
if (ui.button("Save", {.cls = "primary"})) save();
ui.checkbox("Anti-aliasing", aa);
ui.slider("Volume", volume, 0.f, 1.f);
ui.inputText("Name", name);
ui.end();
const cx::gui::DrawData& d = ui.render();
```

`ui.render()` returns `DrawData`, a list of triangles that any renderer can draw.

| Dark | Light |
|---|---|
| ![dark](docs/01_dark.png) | ![light](docs/04_light.png) |
| Text selection, list box, multi-line input | Word wrap and undo |
| ![editor](docs/09_editor_select_all.png) | ![wrap](docs/12_notes_wrap_undo.png) |

## Quick start

A new project needs three things:

| Path | Description |
|---|---|
| `CMakeLists.txt` | Build script |
| `main.cpp` | Your program |
| `external/gui/` | This library (clone and submodule only) |

### Get the library

| Method | Command | Description |
|---|---|---|
| Clone | `git clone https://github.com/cx-cpp/gui external/gui` | Copies the library into your project folder |
| Submodule | `git submodule add https://github.com/cx-cpp/gui external/gui` | Records the library version in your repository |
| FetchContent | none | CMake downloads the library while configuring.<br>No `external/` folder is needed |

- With a submodule, a fresh clone of your own project needs `git clone --recurse-submodules <url>` or `git submodule update --init`.
- With FetchContent, skip this step and use the second `CMakeLists.txt` below.

### CMakeLists.txt

Clone or submodule:

```cmake
cmake_minimum_required(VERSION 3.21)
project(hello_gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/gui)

add_executable(hello_gui main.cpp)
target_link_libraries(hello_gui PRIVATE cx::gui cx::gui_sdl3)
```

FetchContent, replace the `add_subdirectory(external/gui)` line with:

```cmake
include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui.git
  GIT_TAG main
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(gui)
```

| Line | Description |
|---|---|
| `set(CMAKE_CXX_STANDARD 20)` | Your code needs C++20 too, because the library headers use it |
| `add_subdirectory(external/gui)` | Defines `cx::gui`, `cx::gui_sdl3` and the other targets |
| `GIT_TAG main` | Follows the latest version.<br>Use a commit hash for reproducible builds |

CMake targets:

| Target | Description | Header |
|---|---|---|
| `cx::gui` | Core: widgets, styling, layout, text.<br>Always needed.<br>No platform or GPU dependencies | `<cx/gui/gui.h>` |
| `cx::gui_sdl3` | SDL3 window, input, IME, clipboard.<br>Built only if SDL3 is found | `<cx/gui/backend/sdl3.h>` |
| `cx::gui_sdl2` | The same for SDL2.<br>Built only if SDL2 is found | `<cx/gui/backend/sdl2.h>` |
| `cx::gui_gl` | OpenGL 3.3 core / ES 3.0 renderer | `<cx/gui/backend/opengl.h>` |
| `cx::gui_software` | CPU rasteriser for tests and screenshots | `<cx/gui/backend/software.h>` |

To produce `DrawData` for your own engine, link `cx::gui` alone.

### main.cpp

A window with one button, drawn through SDL_Renderer:

```cpp
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <cx/gui/backend/sdl3.h>
#include <cx/gui/gui.h>

int main(int argc, char** argv) {
    const char* font = argc > 1 ? argv[1] : std::getenv("CX_GUI_FONT");
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
    SDL_Window* win = SDL_CreateWindow("hello", 480, 300, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    SDL_Renderer* ren = SDL_CreateRenderer(win, nullptr);

    cx::gui::Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: hello_gui <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(cx::gui::theme::dark());
    cx::gui::sdl3::Backend backend(win, ren);

    int clicks = 0;
    for (bool running = true; running;) {
        for (SDL_Event e; SDL_PollEvent(&e);) {
            if (e.type == SDL_EVENT_QUIT) running = false;
            backend.processEvent(ui, e);
        }
        backend.newFrame(ui);
        ui.newFrame();
        if (ui.begin("Hello")) {
            if (ui.button("Click me")) ++clicks;
            ui.label("Clicked " + std::to_string(clicks) + " times");
            ui.end();
        }
        SDL_SetRenderDrawColor(ren, 11, 12, 15, 255);
        SDL_RenderClear(ren);
        backend.render(ui);
        SDL_RenderPresent(ren);
    }
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
```

| Code | Description |
|---|---|
| `argv[1]`, `CX_GUI_FONT` | Path to a `.ttf` or `.otf` file.<br>The library bundles no font |
| `ui.style.addCss(cx::gui::theme::dark())` | Applies the built-in dark theme.<br>Without a theme, widgets have no backgrounds or borders |
| `backend.processEvent(ui, e)` | Forwards an SDL event to the UI |
| `backend.newFrame(ui)` | Fills in the display size, Shift/Ctrl state, clipboard and frame time.<br>Call it before `ui.newFrame()` |
| `backend.render(ui)` | Draws the UI through SDL_Renderer |

### Build and run

```
cmake -S . -B build -G Ninja
cmake --build build
./build/hello_gui /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf
```

| Command | Description |
|---|---|
| `cmake -S . -B build -G Ninja` | Configures the project.<br>Add `-DCMAKE_PREFIX_PATH=<SDL3 install folder>` if SDL3 is not installed system-wide |
| `cmake --build build` | Builds the program |
| `./build/hello_gui <font>` | Runs it.<br>Any `.ttf` or `.otf` file works |

### If it does not work

| Message | Cause and fix |
|---|---|
| `Target "hello_gui" links to: cx::gui_sdl3 ... but the target was not found` | SDL3 was not found, so the SDL3 backend was skipped.<br>Look for `SDL3 not found: skipping cx_gui_sdl3` in the CMake output, then pass `-DCMAKE_PREFIX_PATH=<SDL3 install folder>` or `-DSDL3_DIR=<folder with SDL3Config.cmake>`.<br>To use SDL2, link `cx::gui_sdl2` and include `<cx/gui/backend/sdl2.h>` |
| `usage: hello_gui <font.ttf>` | No font was given.<br>Pass a font file as the first argument or set `CX_GUI_FONT`.<br>For Korean text use a font that has Hangul |
| `defaulted 'operator==' ... only available with '-std=c++20'` | Your project is compiled below C++20.<br>Set `CMAKE_CXX_STANDARD` to 20 or higher |

## Documentation

| Document | Contents |
|---|---|
| [Usage](docs/usage.md) | Fonts, windows, child regions, text input, styling (CSS and C++), OpenGL backend |
| [Development](docs/development.md) | Building and testing this repository, CMake options, source layout |
