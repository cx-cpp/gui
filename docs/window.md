[English](window.md) | [한국어](window.ko.md)

[README](../README.md) / Window

# Window

Windows, child regions, list boxes and scrolling.

## Contents

- [Example](#example)
- [Options](#options)
- [Resizing](#resizing)
- [Window info](#window-info)
- [Child regions](#child-regions)
- [List boxes](#list-boxes)
- [Scrolling](#scrolling)

## Example

The following program opens two windows with every widget of the library.

![Window example](window_example.png)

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
    Window window("gui example", 760, 420);
    if (!window.ok()) return 1;

    Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: example <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(theme::dark());

    sdl::Renderer renderer(window);
    if (!renderer.ok()) return 1;

    bool enabled = true, more = true;
    float volume = 0.6f;
    int clicks = 0, file = 1;
    std::string name = "gui";
    std::string notes = "Long lines wrap at word boundaries.";
    const std::vector<std::string> files = {"main.cpp", "window.cpp", "style.css", "README.md"};
    std::vector<std::string> log;
    for (int i = 1; i <= 12; ++i) log.push_back("Log line " + std::to_string(i));

    {
        sdl::Backend backend(window, renderer);
        while (!backend.pollEvents(ui).close()) {
            backend.sync(ui);
            ui.newFrame();

            if (ui.begin("Widgets", {.pos = {20, 20}, .width = 390})) {
                ui.label("Buttons", {.cls = "muted"});
                if (ui.button("Default")) ++clicks;
                ui.sameLine();
                if (ui.button("Primary", {.cls = "primary"})) ++clicks;
                ui.sameLine();
                if (ui.button("Danger", {.cls = "danger"})) ++clicks;
                ui.sameLine();
                ui.button("Disabled", {.disabled = true});
                ui.label("Clicked " + std::to_string(clicks) + " times");
                ui.separator();
                ui.checkbox("Enabled", enabled);
                ui.slider("Volume", volume, 0.f, 1.f, "%.2f");
                ui.progress(volume);
                ui.space(8);
                if (ui.header("More", more)) ui.label("Shown while the header is open", {.cls = "muted"});
                ui.end();
            }

            if (ui.begin("Text and lists", {.pos = {430, 20}, .width = 310})) {
                ui.inputText("Name", name);
                ui.inputMultiline("##notes", notes, {.width = -1, .height = 64});
                ui.listBox("files", file, files, {.height = 80});
                if (ui.beginChild("log", {0, 70})) {
                    for (const std::string& line : log) ui.selectable(line.c_str(), false);
                    ui.endChild();
                }
                ui.end();
            }

            renderer.fill(11, 12, 15, 255);
            backend.draw(ui);
            renderer.show();
        }
    }
}
```

- The widget values live in the variables of your program: `bool`, `float`, `int` and `std::string`.
- `ui.begin(title, options)` and `ui.end()` open and close a window. Windows with different titles are different windows.
- `sameLine()` puts the next widget on the same row.
- `{.cls = "primary"}` and `{.cls = "danger"}` select style classes. `{.disabled = true}` disables a widget.
- `slider(label, value, min, max, format)` edits `value` and shows it with `format`. `progress(fraction)` takes a value from 0 to 1.
- `header(label, open)` toggles `open` when it is clicked and returns it.
- The text after `##` in a label is part of the ID and is not displayed.
- `{.width = -1}` fills the rest of the row.
- `listBox` and `beginChild` scroll when they have more rows than fit. See [List boxes](#list-boxes) and [Child regions](#child-regions).
- Build it as in [Getting Started](../README.md#getting-started), with this code as `main.cpp`. Pass a font file as the first argument.

## Options

```cpp
if (ui.begin("Log", {.width = 320, .max_height = 200})) {
    ui.label("Ready");
    ui.end();
}
```

`begin` opens a window and `end` closes it.
The second argument of `begin` sets the options.

| Option | Default | Description |
|---|---|---|
| `pos` | `{40, 40}` | Initial position |
| `width` | `340` | Width in pixels |
| `cls` | none | Style classes of the window |
| `movable` | `true` | Moves the window when the title bar is dragged |
| `resizable` | `true` | `false` disables resizing |
| `max_height` | `0` | `0` makes the height follow the content.<br>A larger value limits the height, and the content scrolls beyond it |
| `min_width` | `160` | Minimum width in pixels |

## Resizing

- Drag the bottom-right corner to change the width and the height.
- Drag the right edge to change the width, or the bottom edge to change the height.
- A direction that the user resized keeps its size. The other direction stays automatic.
- The minimum height is the height of the title bar plus 40 px.

## Window info

```cpp
cx::gui::WindowInfo info;
if (ui.windowInfo("Log", info)) std::printf("%.0f x %.0f\n", info.size.x, info.size.y);
```

`windowInfo(title, info)` fills `info` with the state of a window submitted in the previous frame.
It returns `false` if there is no such window.
Use it to save the layout of the windows.

| Field | Description |
|---|---|
| `pos`, `size` | Position and size |
| `scroll`, `max_scroll` | Vertical scroll offset and its maximum. `max_scroll` is 0 if everything fits |
| `scroll_x`, `max_scroll_x` | The same for the horizontal direction |

## Child regions

```cpp
std::vector<std::string> lines = {"first", "second", "third"};
if (ui.beginChild("log", {0, 120})) {
    for (const std::string& line : lines) ui.selectable(line.c_str(), false);
    ui.endChild();
}
```

`beginChild(id, size)` creates a scrollable region inside a window.

- A width of 0 or less fills the row.
- A child region can contain any widget, including other child regions.
- `selectable(label, selected)` is a row that returns `true` when it is clicked.

## List boxes

```cpp
std::vector<std::string> names = {"a.txt", "b.txt", "c.txt"};
int selected = -1;
if (ui.listBox("files", selected, names, {.height = 126})) std::printf("%s\n", names[selected].c_str());
```

`listBox` returns `true` when the selection changes.

- Click a list box to focus it. Then `Up`, `Down`, `Home` and `End` move the selection.
- The selected item scrolls into view.
- Without `height`, the list shows six rows.

## Scrolling

Windows, child regions and multi-line inputs scroll when the content is larger than the view.
A horizontal scrollbar appears when the content is wider than the view.

| Action | Result |
|---|---|
| Mouse wheel | Scrolls vertically by 48 px for each wheel step |
| `Shift` and the mouse wheel, or a horizontal wheel | Scrolls horizontally |
| Wheel over a region that can only scroll horizontally | Scrolls horizontally |
| Drag the scrollbar thumb | Scrolls to the thumb position |
| Click the scrollbar track | Jumps to the clicked position |

- The wheel scrolls the innermost region under the mouse that can still scroll in that direction. At the end of its range, the enclosing region scrolls.
- Widgets outside the visible area are clipped and do not react to the mouse.
- The look of the scrollbar and the resize grip is set with the `scrollbar` and `grip` rules. See [Styles](usage.md#properties).
