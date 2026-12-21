[English](source-layout.md) | [한국어](source-layout.ko.md)

[Documentation](../index.md) / Development

# Source layout

Directories, source files and naming.
For developers who change gui.

## Contents

- [Directories](#directories)
- [Core sources](#core-sources)
- [Naming](#naming)

## Directories

| Path | Description |
|---|---|
| `include/cx/gui/` | Public headers of the core. `gui.h` includes all of them |
| `include/cx/gui/backend/` | Public headers of the backends |
| `src/` | Implementation of the core. It has no platform or graphics API dependency |
| `backends/` | Implementation of the `software`, `opengl`, `sdl3` and `sdl2` backends |
| `third_party/` | `stb_truetype.h` and `stb_image_write.h` |
| `examples/` | The demo, the screenshot tool and a sample CSS file |
| `tests/` | The core tests and the OpenGL tests |
| `docs/` | Documents and screenshots |

## Core sources

| File | Description |
|---|---|
| `context.cpp` | Frame handling, windows, layout, input state and rendering |
| `widgets.cpp` | Label, button, checkbox, slider, header, progress bar and separator |
| `scroll.cpp` | Scrolling shared by windows, child regions and multi-line inputs. Child regions, selectable rows and list boxes |
| `textedit.cpp` | Text editing for single-line and multi-line input: selection, clipboard, word wrap, undo and redo, and the IME composition |
| `style.cpp` | CSS parser, rules, variables and style resolution |
| `theme.cpp` | The built-in dark and light themes. Both share the same rules and differ in their variables |
| `draw.cpp` | `DrawList`: rounded rectangles, borders, shadows, lines, polygons and text as triangles |
| `font.cpp` | UTF-8 helpers and the glyph atlas |
| `internal.h` | Private definitions shared by the files above |

## Naming

- Code is in the namespace `cx::gui`. Backends are in `cx::gui::sdl3`, `cx::gui::sdl2`, `cx::gui::gl` and `cx::gui::software`.
- Headers are included as `<cx/gui/...>`.
- CMake targets are `cx::gui`, `cx::gui_sdl3`, `cx::gui_sdl2`, `cx::gui_gl` and `cx::gui_software`.
- Macros, CMake options and environment variables start with `CX_GUI_`.
