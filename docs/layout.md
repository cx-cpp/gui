[English](layout.md) | [한국어](layout.ko.md)

[README](../README.md) / Layout

# Layout

Where the widgets of a window are placed.

## Contents

- [Example](#example)
- [Same line](#same-line)
- [Width](#width)
- [Columns](#columns)
- [Table](#table)

## Example

The following program places widgets on one line, sets their widths, and lays them out in columns and in a table.

![Layout example](layout_example.png)

```cpp
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <cx/gui/backend/sdl3.h>
#include <cx/gui/gui.h>

using namespace cx::gui;

int main(int argc, char** argv) {
    const char* font = argc > 1 ? argv[1] : std::getenv("CX_GUI_FONT");
    Window window("layout", 640, 560);
    if (!window.ok()) return 1;

    Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: layout <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(theme::dark());

    sdl::Renderer renderer(window);
    if (!renderer.ok()) return 1;

    float volume = 0.4f;
    const char* names[] = {"A1", "A2", "A3", "B1", "B2", "B3"};
    const char* rows[][3] = {{"main.cpp", "C++", "4 KB"}, {"style.css", "CSS", "2 KB"}, {"logo.png", "Image", "18 KB"}};

    sdl::Backend backend(window, renderer);
    while (!backend.pollEvents(ui).close()) {
        backend.sync(ui);
        ui.newFrame();

        if (auto _ = ui.window("Layout", {.pos = {20, 20}, .width = 600})) {
            ui.label("Same line", {.cls = "muted"});
            ui.button("One");
            ui.sameLine();
            ui.button("Two");
            ui.sameLine(24);
            ui.button("Three");
            ui.space(8);

            ui.label("Width", {.cls = "muted"});
            ui.button("Fills the row", {.width = -1});
            ui.button("Half of the row", {.width = ui.availableWidth() * 0.5f});
            ui.slider("Volume", volume, 0.f, 1.f, "%.2f", {.width = -1});
            ui.space(8);

            ui.label("Columns", {.cls = "muted"});
            if (auto _ = ui.columns(3)) {
                for (const char* name : names) {
                    ui.button(name, {.width = -1});
                    ui.nextColumn();
                }
            }
            ui.space(8);

            ui.label("Table", {.cls = "muted"});
            if (auto _ = ui.table({"Name", "Type", "Size"}, {2.f, 1.f, 1.f})) {
                for (const auto& row : rows) {
                    for (const char* cell : row) {
                        ui.label(cell);
                        ui.nextColumn();
                    }
                }
            }
        }

        renderer.fill(11, 12, 15, 255);
        backend.draw(ui);
        renderer.show();
    }
}
```

- `sameLine()` puts the next widget to the right of the previous one. `sameLine(24)` leaves 24 px between them.
- `space(8)` adds 8 px of empty space.
- `.width = -1` fills the rest of the row, and `ui.availableWidth() * 0.5f` is half of it.
- `columns(3)` makes three equal columns. `nextColumn()` moves to the next cell.
- `table(headers, ratios)` makes columns with a header row. The ratios `{2, 1, 1}` make the first column twice as wide.
- Build it as in [Getting Started](../README.md#getting-started), with this code as `main.cpp`. Pass a font file as the first argument.

## Same line

By default every widget goes below the previous one.

| Function | Description |
|---|---|
| `sameLine(spacing)` | Puts the next widget on the same row as the previous one.<br>`spacing` is the gap in pixels. The default is the `spacing` of the window |
| `space(pixels)` | Moves the next row down by `pixels` |

## Width

The `width` option of a widget sets its width.

| Value | Result |
|---|---|
| `0` | Automatic. The width follows the content of the widget |
| Positive | The width in pixels |
| Negative | Fills the rest of the row |

`availableWidth()` returns the width that is left in the current row. Use it to size a widget as a part of the row.

## Columns

```cpp
if (auto _ = ui.columns(2, {1.f, 3.f})) {
    ui.button("Narrow", {.width = -1});
    ui.nextColumn();
    ui.button("Wide", {.width = -1});
    ui.nextColumn();
}
```

| Function | Description |
|---|---|
| `columns(count, ratios)` | Makes `count` columns. `ratios` are relative widths. Without them the columns are equal |
| `nextColumn()` | Moves to the next column. After the last column it starts the next row |

- Call `nextColumn()` after every cell, including the last cell of a row.
- The columns end when the block ends. The widgets after it use the full width again.
- A widget uses the width of its column. A width of `-1` fills the column.
- A row is as tall as its tallest cell.
- The gap between the columns is the `spacing` of the window.

## Table

```cpp
if (auto _ = ui.table({"Name", "Size"}, {2.f, 1.f})) {
    ui.label("main.cpp");
    ui.nextColumn();
    ui.label("4 KB");
    ui.nextColumn();
}
```

`table(headers, ratios)` makes one column for each header and draws the header row with a line under it.
The cells are filled in the same way as columns, with `nextColumn()` after each cell.
The table ends when the block ends.
