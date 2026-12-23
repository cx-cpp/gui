# gui

English | [한국어](README.ko.md)

`gui` is a C++20 library for building desktop windows from widgets.

Widgets are declared once and stay connected to your variables.
The window is redrawn only when something on screen changes, and the program sleeps while nothing happens.

The look is written in CSS syntax. The library does not include a browser, HTML or JavaScript.

![Memo example](docs/images/memo.png)

## Features

| Feature | Scope |
|---|---|
| Widgets | Label, button, checkbox, single-line text input, image, scroll area |
| Menus | Menu bar, submenus, check items, item lists, shortcuts |
| Layout | Rows and columns with CSS flexbox properties |
| Style | CSS selectors, variables, gradients, shadows, transitions |
| Live style | Reloads the CSS file while the program is running |
| Text | Word wrap, ellipsis, bold, Hangul composition |
| Images | PNG and JPEG |

See [Limitations](docs/usage.md#limitations) for what is not supported.

## Requirements

| Item | Requirement |
|---|---|
| Language | C++20 |
| CMake | 3.21 or newer |
| Git | Needed when SDL3 is downloaded during the build |
| SDL3 | Uses the installed one, or downloads and builds 3.4.8 |

| Platform | Compiler | Status |
|---|---|---|
| Windows | MinGW-w64 GCC 15.2 (MSYS2) | Programs run. Automated tests not run. |
| Linux (Ubuntu 24.04) | GCC 13.3, Clang 18.1 | Automated tests pass |
| Windows | Visual Studio | Not tested |
| macOS | Apple Clang | Not tested |

On Linux, building SDL3 needs the [X11 or Wayland development packages](https://wiki.libsdl.org/SDL3/README-linux).

## Quick start

[gui-template](https://github.com/cx-cpp/gui-template) is a ready-to-build project.

Windows with MinGW:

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

To use the library in an existing project, see [Add to a project](docs/usage.md#add-to-a-project).

## Example

This program draws the window shown above.

```cpp
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <string>

using namespace cx::gui;

int main() {
    Window window("Memo", 480, 360);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) {
        std::printf("%s\n%s\n", window.error().c_str(), renderer.error().c_str());
        return 1;
    }

    std::string typed;
    std::string notes;
    int count = 0;

    auto add = [&] {
        if (typed.empty()) return;
        ++count;
        notes += std::to_string(count) + ". " + typed + "\n";
        typed.clear();
    };

    Ui ui(window, renderer);
    ui.add(column(
        style("title", label("Notes: ", count)),
        row(input("Write a note and press Enter", typed, add), button("Add", add)),
        style("notes", scroll(180, label(notes)))));

    if (!ui.loadStyle("assets/style.css"))
        std::printf("%s\n", ui.styleError().c_str());

    ui.run();
}
```

| Step | Code |
|---|---|
| Create the window | `Window`, `Renderer` |
| Check for errors | `ok()`, `error()` |
| Declare the widgets | `ui.add(...)` |
| Load the style | `ui.loadStyle(...)` |
| Run until the window closes | `ui.run()` |

The style file is [examples/memo/assets/style.css](examples/memo/assets/style.css).

## Documentation

| Document | Contents |
|---|---|
| [Usage](docs/usage.md) | Setup, widgets, menus, files, troubleshooting, limitations |
| [Style](docs/style.md) | Selectors, properties and values |
| [Contributing](CONTRIBUTING.md) | Build, tests, project structure, pull requests |

## Version

There is no numbered release yet. The API can change between commits on `main`.

To keep a build reproducible, set `GIT_TAG` to a commit hash instead of `main`.

## License

No license has been chosen for this project yet.

| Dependency | License |
|---|---|
| [SDL3](https://github.com/libsdl-org/SDL) | zlib |
| [stb_truetype, stb_image](https://github.com/nothings/stb) | Public domain or MIT |
