# Contributing

English | [한국어](CONTRIBUTING.ko.md)

## Development setup

| Platform | Setup |
|---|---|
| Windows | MSYS2 with the ucrt64 packages `mingw-w64-ucrt-x86_64-gcc` and `mingw-w64-ucrt-x86_64-cmake`, plus Git |
| Linux | GCC or Clang with C++20, CMake 3.21 or newer, Git, the X11 or Wayland development packages for SDL3 |

The first build downloads and compiles SDL3 when it is not installed.

## Build and test

```
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

With MinGW on Windows, add `-G "MinGW Makefiles"` to the third command.

| Item | Detail |
|---|---|
| Display | Not needed. The tests use the dummy video driver of SDL3. |
| Font | 18 tests need DejaVu Sans at `/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf` (`fonts-dejavu-core` on Ubuntu). Without it they are reported as skipped. |
| Skipped without the font | `collapse` `contextmenu` `dialog` `icon` `input` `list` `parts` `spin` `splitter` `statusbar` `table` `tabs` `text` `textarea` `toast` `toggle` `tooltip` `tree` |
| File dialog test | `filedialog` is built only on Linux and checks that a dialog that cannot open returns an empty value |
| Verified on | Ubuntu 24.04 with GCC 13.3 and Clang 18.1, also with AddressSanitizer and UndefinedBehaviorSanitizer |
| Not run | Automated tests on Windows and macOS |

The repository has functional tests only. There are no performance tests and no benchmark results.

To run one test, give its name: `ctest --test-dir build -R tabs --output-on-failure`.

To check memory errors with GCC or Clang on Linux:

```
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"
cmake --build build-asan
ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build-asan --output-on-failure
```

Leak detection is off here because font and video libraries of the system can also report leaks.

## Project structure

| Path | Contents |
|---|---|
| `include/cx/gui/` | Public headers |
| `src/` | Implementation and internal headers |
| `tests/` | One test program for each area |
| `examples/` | Example programs |
| `docs/` | Documentation |
| `third_party/` | `stb_truetype.h`, `stb_image.h`, `nanosvg.h` and `nanosvgrast.h` |
| `assets/icons/` | Built-in icons. CMake turns them into `cx_gui_icons.cpp` in the build folder. Add an SVG file here to add a built-in icon. |

| Source | Role |
|---|---|
| `window.cpp` `renderer.cpp` | Window, input, file dialogs and drawing through SDL3 |
| `ui.cpp` | Widgets, events, focus, menus, pop-ups, dialogs, tooltips and toasts |
| `input.cpp` | Text editing for `input`, `textarea` and `spin` |
| `part.cpp` | Styleable widget parts such as `checkbox::box`, and scroll bars |
| `icon.cpp` | `icon()`, SVG drawing with nanosvg, `mark-shape` drawing |
| `draw.cpp` | Draw commands collected before rendering |
| `box.cpp` | Row and column layout |
| `css.cpp` `color.cpp` `motion.cpp` | CSS parsing, the built-in style, colors and transitions |
| `font.cpp` `text.cpp` `image.cpp` | Glyphs, line breaking and pictures |
| `file.cpp` | Reading and writing files, file search and system fonts |

| Public header | Contents |
|---|---|
| `ui.hpp` | `Ui` and every widget function. Includes the other headers. |
| `window.hpp` | `Window`, window options, `FileFilter`, `FileDialog` |
| `renderer.hpp` `draw.hpp` | `Renderer`, colors and draw commands |
| `event.hpp` | `Event`, `Key` |
| `font.hpp` `image.hpp` | `Font`, `Image` |
| `layout.hpp` `look.hpp` | Layout and look values that CSS sets |
| `cursor.hpp` | Mouse pointer shapes |

## Code rules

| Item | Rule |
|---|---|
| Standard | C++20 |
| Indentation | 4 spaces |
| Types | `PascalCase` |
| Functions | `camelCase` |
| Variables | `snake_case`, with a trailing `_` for private members |
| Constants | `kName` |
| Public headers | Do not include SDL3 headers |
| Helpers in public headers | Functions, traits and types that the headers need but users do not write go in `namespace cx::gui::detail` |
| Warnings | None with `-Wall -Wextra` |
| Redrawing | Redraw only when something on screen changes |

## Branches and pull requests

1. Create a branch from `main`. Do not push to `main` directly.
2. Add or update a test for the change.
3. Run every test.
4. Update both the English and Korean documents when behavior changes, and add the change to [CHANGES.md](CHANGES.md) and [CHANGES.ko.md](CHANGES.ko.md).
5. Open a pull request to `main` and describe what changes for the user.

Write commit messages in English, start them with a verb and keep one topic in each commit.

```
Add images
Break long words instead of widening a row
```

## Issues

Use [GitHub Issues](https://github.com/cx-cpp/gui/issues).

| Kind | Include |
|---|---|
| Bug | Smallest code that shows it, expected result, actual result, operating system, compiler |
| Feature | The problem to solve and an example of the code you want to write |
