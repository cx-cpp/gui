# gui

English | [한국어](README.ko.md)

`gui` (`cx::gui`) is a C++20 library for building desktop windows from widgets.

Widgets are declared once and stay connected to your variables, so there is no code that copies values between the screen and the program.

The window is redrawn only when something on screen changes, and the program sleeps while nothing happens.

The look is written in CSS syntax. A light built-in style is applied first, and your CSS overrides it.

![Music player example](docs/images/player.png)

The code of this window is in [Examples](docs/examples.md#player).

- [Features](#features)
- [Requirements](#requirements)
- [Install and build](#install-and-build)
- [Usage](#usage)
- [Project structure](#project-structure)
- [API documentation](#api-documentation)
- [Tests](#tests)
- [Troubleshooting](#troubleshooting)
- [Contributing](#contributing)
- [Version and compatibility](#version-and-compatibility)
- [License](#license)

## Features

| Feature | Scope |
|---|---|
| Text | `label`, `pick`, word wrap, ellipsis, bold |
| Buttons and choices | `button`, `checkbox`, `radio`, `toggle` |
| Text input | `input` (one line), `textarea` (several lines), placeholder text, selection, clipboard, Hangul composition |
| Numbers | `spin`, `slider`, `progress` |
| Lists | `combo`, `list`, `table` (sortable, resizable columns), `tree` (expandable rows) |
| Containers | `column`, `row`, `scroll`, `hsplit` and `vsplit` (minimum sizes, panes that fold), `collapse`, `tabs` |
| Overlays | `dialog` (modal), `tooltip`, `contextmenu`, toast notifications |
| Window parts | System title bar or one built from widgets, menu bar with submenus and shortcuts, status bar |
| Keyboard | Tab and Shift+Tab focus, arrow keys, Enter, Space, Escape, menu key |
| Building widgets | Widget functions return a `NodePtr`. `.icon()`, `.style()`, `.enabled()` and `.tooltip()` can follow any of them. |
| Layout | Rows and columns with CSS flexbox properties |
| Style | CSS selectors, states, widget parts (`checkbox::box`), variables, gradients, shadows, transitions, outlines |
| Style files | `@import` splits the CSS into several files. Paths are relative to the importing file. |
| Live style | Reloads the CSS file and every imported file while the program is running |
| Icons | 44 built-in SVG icons drawn in the text color, your own SVG or PNG files, icons in buttons, menus, tabs, toggles and sections |
| Images | PNG and JPEG |
| Files | Reading and writing files, native open, save and folder dialogs |

All features in this table are implemented and have automated tests. The native file dialogs are tested only for the case where no dialog can open. No feature is experimental.

See [Limitations](docs/usage.md#limitations) for what is not supported.

## Requirements

| Item | Requirement |
|---|---|
| Language | C++20 |
| Build tool | CMake 3.21 or newer |
| Git | Needed when SDL3 is downloaded during the build |
| SDL3 | Uses the installed one, or downloads and builds 3.4.8. Linked statically. |
| Fonts | A system font is loaded at start. A `.ttf` or `.ttc` file can be set with `setFont`. |

| Platform | Compiler | Status |
|---|---|---|
| Windows | MinGW-w64 GCC 15.2 (MSYS2 ucrt64) | Programs build and run, checked by hand. Automated tests not run. |
| Linux (Ubuntu 24.04) | GCC 13.3, Clang 18.1 | Automated tests pass, also with AddressSanitizer |
| Windows | Visual Studio | Not tested |
| macOS | Apple Clang | Not tested |

On Linux, building SDL3 needs the [X11 or Wayland development packages](https://wiki.libsdl.org/SDL3/README-linux).

The file dialogs on Linux need `xdg-desktop-portal` or `zenity` at run time.

## Install and build

### Start a new project

[gui-template](https://github.com/cx-cpp/gui-template) is a ready-to-build project.

Windows with MinGW (PowerShell):

```
git clone --depth 1 https://github.com/cx-cpp/gui-template myapp
cd myapp
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
.\build\myapp.exe
```

Linux:

```
git clone --depth 1 https://github.com/cx-cpp/gui-template myapp
cd myapp
cmake -S . -B build
cmake --build build
./build/myapp
```

The first build also compiles SDL3 and takes a few minutes.

### Add to an existing project

```cmake
include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui
  GIT_TAG main)
FetchContent_MakeAvailable(gui)

target_link_libraries(myapp PRIVATE cx::gui)
```

| Option | Default | Effect |
|---|---|---|
| `CX_GUI_FETCH_SDL` | `ON` | Downloads SDL3 when it is not installed |
| `CX_GUI_BUILD_EXAMPLES` | `ON` only for this repository | Builds the examples |
| `CX_GUI_BUILD_TESTS` | `ON` only for this repository | Builds the tests |

The build makes the static library `cx_gui` with the alias `cx::gui` inside your build folder.

There is no install step and nothing is copied to a system folder. Link it from the same CMake build, as above.

### Add with stoke

[stoke](https://github.com/dvdsvds/stoke) creates a CMake project, adds libraries from GitHub repositories, and builds and runs the result.

```
stoke init myapp
cd myapp
stoke add cx-cpp/gui@main --target cx_gui
stoke build
stoke run
```

Installing stoke, pinning a commit, a first `main.cpp` and the `assets` folder are described in [stoke](docs/usage.md#stoke).

### Build this repository

```
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
```

On Windows with MinGW, add `-G "MinGW Makefiles"` to the first `cmake` command.

The examples are built as `build/cx_gui_example_window` and as `cx_gui_example_player`, `cx_gui_example_showcase` and `cx_gui_example_memo` in `build/examples/<name>/`, next to a copy of their `assets` folder.

## Usage

```cpp
#include <cx/gui/ui.hpp>

using namespace cx::gui;

int main() {
    Window window("Counter", 360, 200);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) return 1;

    int count = 0;
    Ui ui(window, renderer);
    ui.add(column(label("Count: ", count),
                  button("Add", [&] { ++count; }).icon("plus"),
                  button("Quit", [&] { ui.close(); })));
    ui.run();
}
```

| Step | Code | Role |
|---|---|---|
| Initialize | `Window`, `Renderer` | Opens the window and its drawing surface. Check `ok()`, the reason is in `error()`. |
| Set up | `Ui ui(window, renderer)`, `ui.add(...)` | Builds the widget tree. Widgets keep references to your variables. |
| Style | `ui.loadStyle("assets/style.css")` | Optional. Overrides the built-in light style. |
| Run | `ui.run()` | Handles events, runs widget functions and redraws when something changed |
| End | `ui.close()` or closing the window | `run()` returns, then objects are destroyed in reverse order |

Setup, title bars, fonts, files, timers and threads are described in [Usage](docs/usage.md).

## Project structure

| Path | Contents |
|---|---|
| `include/cx/gui/` | Public API. `ui.hpp` includes everything a program needs. |
| `src/` | Internal implementation. Not part of the API. |
| `assets/icons/` | Built-in icons as SVG files, compiled into the library |
| `third_party/` | `stb_truetype.h`, `stb_image.h`, `nanosvg.h` and `nanosvgrast.h` |
| `tests/` | Automated tests, one program per area |
| `examples/` | Example programs with their `assets` folders |
| `docs/` | Documentation and screenshots |

The files are listed one by one in [Contributing](CONTRIBUTING.md#project-structure).

## API documentation

| Document | Contents |
|---|---|
| [Widgets](docs/widgets.md) | Every widget and `Ui` function: arguments, return values, ownership, keyboard, CSS parts and states |
| [Usage](docs/usage.md) | Program flow, window options, layout, fonts, files, timers, threads, platform differences, troubleshooting, limitations |
| [Style](docs/style.md) | Selectors, states, parts, properties, values, splitting into files and the built-in style |
| [Examples](docs/examples.md) | Complete programs with code and screenshots |
| [Changes](CHANGES.md) | Changes and how to move code to them |

## Tests

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests open windows with SDL's `dummy` video driver and the `software` renderer, so no screen is needed.

They are functional tests only. There are no performance tests or benchmark results.

Tests that measure text need the font DejaVu Sans (`fonts-dejavu-core` on Ubuntu). Without it they are skipped, not failed.

Testing with AddressSanitizer is described in [Contributing](CONTRIBUTING.md#build-and-test).

## Troubleshooting

| Problem | Cause and fix |
|---|---|
| `SDL3 was not found` | `CX_GUI_FETCH_SDL` is `OFF` and SDL3 is not installed. Turn it on or install SDL3. |
| SDL3 does not build on Linux | The X11 or Wayland development packages are missing |
| `window.ok()` is `false` | Read `window.error()`. Often there is no display. |
| A file dialog returns an empty value on Linux | `xdg-desktop-portal` or `zenity` is not installed |
| The style does nothing | `loadStyle` returned `false`. Read `ui.styleError()`. |
| VS Code underlines `button` and a few other functions with "identifier is undefined", but the program builds | IntelliSense reads the code as C++17, which drops the functions declared with `requires`. Open the project folder in VS Code, pick a C/C++ configuration that uses the project's `compile_commands.json`, or set `"cppStandard": "c++20"` in `.vscode/c_cpp_properties.json`. |

More build and run-time problems, and the full list of limitations, are in [Troubleshooting](docs/usage.md#troubleshooting) and [Limitations](docs/usage.md#limitations).

When you report a problem, include the operating system, the compiler and its version, the CMake version and the commit of this library.

## Contributing

[Contributing](CONTRIBUTING.md) describes the development setup, code rules, branches, commits, pull requests and how to report bugs or suggest features.

## Version and compatibility

There is no numbered release yet. The API can change between commits on `main`, also in ways that break existing code.

Breaking changes and how to move code to them are recorded in [Changes](CHANGES.md).

To keep a build reproducible, set `GIT_TAG` to a commit hash instead of `main`.

## License

This project uses the [MIT License](LICENSE).

| Dependency | License | Where |
|---|---|---|
| [SDL3](https://github.com/libsdl-org/SDL) | zlib | Downloaded during the build, not stored in this repository |
| [stb_truetype, stb_image](https://github.com/nothings/stb) | Public domain or MIT | `third_party/`, with the license text at the end of each file |
| [nanosvg, nanosvgrast](https://github.com/memononen/nanosvg) | zlib | `third_party/`, with the license text at the start of each file |
