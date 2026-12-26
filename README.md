# gui

English | [한국어](README.ko.md)

`gui` (`cx::gui`) is a C++20 library for building desktop applications from widgets.

Widgets are declared once and bound to program variables. A widget shows the current value of its variable and writes user input back to it, so no code is needed to copy values between the UI and the program.

Styles are written in CSS syntax. The library applies a built-in light style, and application CSS overrides it.

![Music player example](docs/images/player.png)

The source of this window is in [Examples](docs/examples.md#player).

- [Features](#features)
- [Requirements](#requirements)
- [Installation and build](#installation-and-build)
- [Usage](#usage)
- [API reference](#api-reference)
- [Project structure](#project-structure)
- [Testing](#testing)
- [Troubleshooting](#troubleshooting)
- [Contributing](#contributing)
- [Versioning and compatibility](#versioning-and-compatibility)
- [License](#license)

## Features

| Feature | Scope |
|---|---|
| Text | `label`, `pick`, word wrap, ellipsis, bold text |
| Buttons and choices | `button`, `checkbox`, `radio`, `toggle` |
| Text input | `input` (single line), `textarea` (multi-line), placeholder text, selection, clipboard, Hangul IME composition |
| Numbers | `spin`, `slider`, `progress` |
| Lists | `combo`, `list`, `table` (sortable, resizable columns), `tree` (expandable rows) |
| Containers | `column`, `row`, `scroll`, `hsplit` and `vsplit` (minimum sizes, collapsible panes), `collapse`, `tabs` (fixed pages, or one closable tab per vector element), `tabbar` (row of tabs only), `pages` (content of one page, without tabs), `spacer` |
| Overlays | `dialog` (modal), `tooltip`, `contextmenu`, toast notifications |
| Windows | Several windows in one program with `App`, owner and modal windows |
| Window parts | System title bar or a title bar made of widgets, menu bar with submenus, shortcuts and other widgets, status bar |
| Keyboard | Tab and Shift+Tab focus navigation, arrow keys, Enter, Space, Esc, menu key |
| Method chaining | `.icon()`, `.style()`, `.enabled()`, `.tooltip()`, `.onClick()`, `.onChange()`, `.onSubmit()`, `.onOpen()` and `.shortcut()` on any widget function |
| Layout | Rows and columns with CSS flexbox properties |
| Styling | CSS selectors, pseudo-classes, pseudo-elements (`checkbox::box`), variables, gradients, shadows, transitions, outlines |
| Style files | `@import` with paths relative to the importing file, reloading of every imported file at runtime |
| Icons | 44 built-in SVG icons colored with the text color, SVG and PNG files, icons in buttons, menus, tabs, toggles and sections |
| Images | PNG and JPEG |
| Files | `readText` and `writeText` for UTF-8 text files (byte order mark, line ends, safe replace), native open, save and folder dialogs |

Every feature in this table has automated tests. The native file dialogs are tested only for the case where no dialog can be opened. No feature is experimental.

Unsupported features are listed in [Limitations](docs/usage.md#limitations).

## Requirements

| Item | Requirement |
|---|---|
| Language | C++20 |
| Build system | CMake 3.21 or newer |
| Git | Required when SDL3 is downloaded during the build |
| SDL3 | Uses an installed SDL3, or downloads and builds 3.4.8. Linked statically. |
| Fonts | A system font is loaded at startup. A `.ttf` or `.ttc` file can be set with `setFont`. |

| Platform | Compiler | Status |
|---|---|---|
| Windows | MinGW-w64 GCC 15.2 (MSYS2 ucrt64) | Programs build and run, checked manually. Automated tests not run. |
| Linux (Ubuntu 24.04) | GCC 13.3, Clang 18.1 | Automated tests pass, also with AddressSanitizer |
| Windows | Visual Studio | Not tested |
| macOS | Apple Clang | Not tested |

On Linux, building SDL3 requires the [X11 or Wayland development packages](https://wiki.libsdl.org/SDL3/README-linux).

On Linux, the file dialogs require `xdg-desktop-portal` or `zenity` at runtime.

## Installation and build

### New project from the template

[gui-template](https://github.com/cx-cpp/gui-template) is a project that builds as is.

Windows with MinGW (PowerShell):

```powershell
git clone --depth 1 https://github.com/cx-cpp/gui-template myapp
cd myapp
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
.\build\myapp.exe
```

Linux:

```bash
git clone --depth 1 https://github.com/cx-cpp/gui-template myapp
cd myapp
cmake -S . -B build
cmake --build build
./build/myapp
```

The first build also compiles SDL3.

### Existing CMake project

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
| `CX_GUI_BUILD_EXAMPLES` | `ON` only when this repository is the top-level project | Builds the examples |
| `CX_GUI_BUILD_TESTS` | `ON` only when this repository is the top-level project | Builds the tests |

The build produces the static library `cx_gui` with the alias `cx::gui` in the build folder. There is no install step, and nothing is copied to system folders.

### stoke

[stoke](https://github.com/dvdsvds/stoke) creates CMake projects, adds libraries from GitHub repositories, and builds and runs the result.

```bash
stoke init myapp
cd myapp
stoke add cx-cpp/gui@main --target cx_gui
stoke build
stoke run
```

Installing stoke, pinning a commit, a first `main.cpp` and the `assets` folder are described in [Usage](docs/usage.md#stoke).

### This repository

```bash
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
```

With MinGW on Windows, add `-G "MinGW Makefiles"` to the first `cmake` command.

The examples are built as `build/cx_gui_example_window`, and as `cx_gui_example_player`, `cx_gui_example_showcase`, `cx_gui_example_memo` and `cx_gui_example_notepad` in `build/examples/<name>/` next to a copy of their `assets` folder.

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
    ui.add(
        column(
            label("Count: ", count),
            button("Add").icon("plus").onClick([&] { ++count; }),
            button("Quit").onClick([&] { ui.close(); })
        )
    );
    ui.run();
}
```

The example shows a counter. The label is bound to `count`, and the first button increments it.

| Step | Code | Role |
|---|---|---|
| Initialization | `Window`, `Renderer` | Create the window and its drawing surface. `ok()` reports success, and `error()` returns the reason for a failure. |
| Setup | `Ui ui(window, renderer)`, `ui.add(...)` | Add widgets. Widgets keep references to bound variables. |
| Style | `ui.loadStyle("assets/style.css")` | Optional. Overrides the built-in style. |
| Run | `ui.run()` | Processes events until the window closes or `ui.close()` is called |
| Cleanup | End of `main` | Objects are destroyed in reverse order of declaration |

Program structure, multiple windows, fonts, file paths, timers and threads are described in [Usage](docs/usage.md).

## API reference

| Document | Contents |
|---|---|
| [Widgets](docs/widgets.md) | Widget and `Ui` functions: signatures, parameters, ownership, callbacks, keyboard behavior |
| [Style](docs/style.md) | CSS: loading, built-in style, selectors, pseudo-classes, pseudo-elements, properties, `@import`, widget reference |
| [Usage](docs/usage.md) | Project setup, program structure, multiple windows, fonts, file paths, timers, lifetime and threads, platform differences, troubleshooting, limitations |
| [Examples](docs/examples.md) | Complete programs with source and screenshots |
| [Changes](CHANGES.md) | Changes and migration steps |

## Project structure

| Path | Contents |
|---|---|
| `include/cx/gui/` | Public headers. `ui.hpp` includes everything a program needs. |
| `src/` | Implementation. Not part of the API. |
| `assets/icons/` | Built-in icons as SVG files, compiled into the library |
| `third_party/` | `stb_truetype.h`, `stb_image.h`, `nanosvg.h` and `nanosvgrast.h` |
| `tests/` | Automated tests, one program per area |
| `examples/` | Example programs with their `assets` folders |
| `docs/` | Documentation and screenshots |

Each source file is described in [Contributing](CONTRIBUTING.md#project-structure).

## Testing

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests use the `dummy` video driver and the `software` renderer of SDL3, so no display is required.

The test suite contains functional tests only. There are no performance tests or benchmark results.

Tests that measure text require the DejaVu Sans font (`fonts-dejavu-core` on Ubuntu). Without the font, these tests are reported as skipped.

Testing with AddressSanitizer is described in [Contributing](CONTRIBUTING.md#build-and-test).

## Troubleshooting

| Problem | Cause and solution |
|---|---|
| `SDL3 was not found` | `CX_GUI_FETCH_SDL` is `OFF` and SDL3 is not installed. Set the option to `ON` or install SDL3. |
| SDL3 fails to build on Linux | The X11 or Wayland development packages are missing |
| `window.ok()` returns `false` | Check `window.error()`. A common cause is a missing display. |
| A file dialog returns an empty value on Linux | `xdg-desktop-portal` or `zenity` is not installed |
| The style has no effect | `loadStyle` returned `false`. Check `ui.styleError()`. |
| VS Code reports "identifier is undefined" for `button` and a few other functions, but the program builds | IntelliSense parses the code as C++17 and ignores declarations with `requires`. Open the project folder in VS Code, select a C/C++ configuration that uses the project's `compile_commands.json`, or set `"cppStandard": "c++20"` in `.vscode/c_cpp_properties.json`. |

Further build and runtime errors and the full list of limitations are in [Troubleshooting](docs/usage.md#troubleshooting) and [Limitations](docs/usage.md#limitations).

When reporting a problem, include the operating system, the compiler and its version, the CMake version and the commit of this library.

## Contributing

[Contributing](CONTRIBUTING.md) describes the development environment, code style, branches, commits, pull requests, bug reports and feature requests.

## Versioning and compatibility

There is no numbered release yet. The API can change between commits on `main`, including breaking changes.

Breaking changes and migration steps are recorded in [Changes](CHANGES.md).

For reproducible builds, set `GIT_TAG` to a commit hash instead of `main`.

## License

This project is licensed under the [MIT License](LICENSE).

| Dependency | License | Location |
|---|---|---|
| [SDL3](https://github.com/libsdl-org/SDL) | zlib | Downloaded during the build, not included in this repository |
| [stb_truetype, stb_image](https://github.com/nothings/stb) | Public domain or MIT | `third_party/`, license text at the end of each file |
| [nanosvg, nanosvgrast](https://github.com/memononen/nanosvg) | zlib | `third_party/`, license text at the start of each file |
