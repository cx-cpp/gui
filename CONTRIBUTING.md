# Contributing

English | [한국어](CONTRIBUTING.ko.md)

## Development environment

| Platform | Setup |
|---|---|
| Windows | MSYS2 with the ucrt64 packages `mingw-w64-ucrt-x86_64-gcc` and `mingw-w64-ucrt-x86_64-cmake`, and Git |
| Linux | GCC or Clang with C++20 support, CMake 3.21 or newer, Git, and the X11 or Wayland development packages for SDL3 |

When SDL3 is not installed, the first build downloads and compiles it.

## Build and test

```bash
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

With MinGW on Windows, add `-G "MinGW Makefiles"` to the first `cmake` command.

| Item | Details |
|---|---|
| Display | Not required. The tests use the `dummy` video driver of SDL3. |
| Font | 18 tests require DejaVu Sans at `/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf` (`fonts-dejavu-core` on Ubuntu). Without the font, they are reported as skipped. |
| Tests that require the font | `collapse` `contextmenu` `dialog` `icon` `input` `list` `parts` `spin` `splitter` `statusbar` `table` `tabs` `text` `textarea` `toast` `toggle` `tooltip` `tree` |
| File dialog test | `filedialog` is built only on Linux and checks that a dialog that cannot be opened returns an empty value |
| Verified environment | Ubuntu 24.04 with GCC 13.3 and Clang 18.1, also with AddressSanitizer and UndefinedBehaviorSanitizer |
| Not run | Automated tests on Windows and macOS |

The repository contains functional tests only. There are no performance tests or benchmark results.

To run a single test, pass its name: `ctest --test-dir build -R tabs --output-on-failure`.

To check for memory errors with GCC or Clang on Linux:

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"
cmake --build build-asan
ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build-asan --output-on-failure
```

Leak detection is disabled because system font and video libraries can report leaks of their own.

## Project structure

| Path | Contents |
|---|---|
| `include/cx/gui/` | Public headers |
| `src/` | Implementation and internal headers |
| `tests/` | One test program per area |
| `examples/` | Example programs |
| `docs/` | Documentation |
| `third_party/` | `stb_truetype.h`, `stb_image.h`, `nanosvg.h` and `nanosvgrast.h` |
| `assets/icons/` | Built-in icons. CMake generates `cx_gui_icons.cpp` from them in the build folder. Adding an SVG file here adds a built-in icon. |

| Source file | Role |
|---|---|
| `window.cpp` `renderer.cpp` | Window, input, file dialogs and rendering through SDL3 |
| `app.cpp` | `App`: several windows in one event loop, closing and modal windows |
| `ui.cpp` | Widgets, events, focus, menus, pop-ups, dialogs, tooltips and toasts |
| `input.cpp` | Text editing for `input`, `textarea` and `spin` |
| `part.cpp` | Pseudo-elements such as `checkbox::box`, and scroll bars |
| `icon.cpp` | `icon()`, SVG rendering with nanosvg, `mark-shape` rendering |
| `draw.cpp` | Draw commands collected before rendering |
| `box.cpp` | Row and column layout |
| `css.cpp` `color.cpp` `motion.cpp` | CSS parser, built-in style, colors and transitions |
| `font.cpp` `text.cpp` `image.cpp` | Glyphs, line breaking and images |
| `file.cpp` | File reading and writing, path search and system fonts |

| Public header | Contents |
|---|---|
| `ui.hpp` | `Ui`, every widget function, `NodePtr`, `TreeNode`, `Pane`. Includes the other headers. |
| `app.hpp` | `App` |
| `window.hpp` | `Window`, `WindowOptions`, `FileFilter`, `Size` |
| `renderer.hpp` | `Renderer` |
| `draw.hpp` | `Color` |
| `event.hpp` | `Event`, `EventType`, `Key`, `MouseButton` |
| `font.hpp` | `Font` |
| `text_file.hpp` | `readText`, `writeText`, `LineEnd` |
| `image.hpp` `layout.hpp` `look.hpp` `cursor.hpp` | Internal types in `cx::gui::detail` that the other headers need |

## Code style

| Item | Rule |
|---|---|
| Standard | C++20 |
| Indentation | 4 spaces |
| Types | `PascalCase` |
| Functions | `camelCase` |
| Variables | `snake_case`, with a trailing `_` for private members |
| Constants | `kName` |
| Public headers | Must not include SDL3 headers |
| Helpers in public headers | Functions, traits and types that the headers need but users do not call go in `namespace cx::gui::detail` |
| Warnings | None with `-Wall -Wextra` |
| Rendering | Redraw only when something on screen changes |

## Documentation

| Item | Rule |
|---|---|
| Languages | Every document exists in English and Korean. Both versions cover the same facts and use the same code. |
| CSS | Selectors, pseudo-classes and pseudo-elements are documented only in `docs/style.md` |
| Code blocks | Always specify the language: `cpp`, `css`, `cmake`, `bash`, `powershell` or `text` |
| Examples | Must compile against the current API |
| Line breaks | A call that does not fit in 80 columns puts each argument on its own line, indented by 4 spaces, and the closing parenthesis on its own line at the indentation of the call. A call that fits stays on one line. Inside a broken call, `column`, `row`, `hsplit` and `vsplit` are always broken, so the layout tree is visible. |

```cpp
ui.add(
    row(
        column(
            label("Left"),
            button("A", [] {})
        ),
        column(
            label("Right"),
            button("B", [] {})
        )
    )
);
```

## Branches and pull requests

1. Create a branch from `main`. Do not push to `main` directly.
2. Add or update tests for the change.
3. Run every test.
4. When behavior changes, update the English and Korean documents and add the change to [CHANGES.md](CHANGES.md) and [CHANGES.ko.md](CHANGES.ko.md).
5. Open a pull request against `main` and describe the change from the user's perspective.

Write commit messages in English, start them with a verb, and limit each commit to one topic.

```text
Add images
Break long words instead of widening a row
```

## Issues

Use [GitHub Issues](https://github.com/cx-cpp/gui/issues).

| Type | Include |
|---|---|
| Bug report | Minimal code that reproduces the problem, expected result, actual result, operating system, compiler |
| Feature request | The problem to solve and an example of the intended code |
