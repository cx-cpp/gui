# Contributing

English | [한국어](CONTRIBUTING.ko.md)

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
| Font | The `text` and `input` tests are skipped when no test font is installed |
| Verified on | Ubuntu 24.04 with GCC 13.3 and Clang 18.1 |

The repository has functional tests only. There is no benchmark.

To check memory errors with GCC or Clang on Linux:

```
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"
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
| `third_party/` | `stb_truetype.h` and `stb_image.h` |

| Source | Role |
|---|---|
| `window.cpp` `renderer.cpp` | Window, input and drawing through SDL3 |
| `ui.cpp` `input.cpp` | Widgets, events, menus and text input |
| `box.cpp` | Row and column layout |
| `css.cpp` `color.cpp` `motion.cpp` | CSS, colors and transitions |
| `font.cpp` `text.cpp` `image.cpp` | Glyphs, line breaking and pictures |
| `file.cpp` | File search and system fonts |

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
| Warnings | None with `-Wall -Wextra` |
| Redrawing | Redraw only when something on screen changes |

## Pull requests

1. Create a branch from `main`.
2. Add or update a test for the change.
3. Run every test.
4. Update both the English and Korean documents when behavior changes.
5. Open a pull request to `main` and describe what changes for the user.

Start a commit message with a verb and keep one topic in each commit.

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
