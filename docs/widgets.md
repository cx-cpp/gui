[English](widgets.md) | [한국어](widgets.ko.md)

[README](../README.md) / Widgets

# Widgets

The widgets of gui. Windows are described in [Window](window.md), and where widgets are placed in [Layout](layout.md).

## Contents

- [Example](#example)
- [Common options](#common-options)
- [Widget list](#widget-list)
- [List box](#list-box)
- [Combo box](#combo-box)
- [Tab bar](#tab-bar)
- [Tree](#tree)
- [Color picker](#color-picker)
- [Style classes](#style-classes)

## Example

The following program shows the widgets in three windows: basic widgets, widgets that choose a value, and a tab bar with a table and columns.

![Widgets example](widgets_example.png)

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
    Window window("widgets", 980, 560);
    if (!window.ok()) return 1;

    Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: widgets <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(theme::dark());

    sdl::Renderer renderer(window);
    if (!renderer.ok()) return 1;

    bool enabled = true, more = true, project = true, src = true;
    float volume = 0.6f;
    int clicks = 0, size = 1, mode = 1, file = 1, tab = 0, picked = 0;
    Color tint = Color::hex(0x5b8cff);
    std::string name = "gui";
    std::string notes = "Long lines wrap at word boundaries.";
    const std::vector<std::string> modes = {"Fast", "Balanced", "Small"};
    const std::vector<std::string> files = {"main.cpp", "window.cpp", "style.css", "README.md"};
    const std::vector<std::string> tabs = {"Table", "Columns"};
    const char* rows[][2] = {{"main.cpp", "4 KB"}, {"window.cpp", "12 KB"}, {"style.css", "2 KB"}};

    sdl::Backend backend(window, renderer);
    while (!backend.pollEvents(ui).close()) {
        backend.sync(ui);
        ui.newFrame();

        if (ui.begin("Basic", {.pos = {20, 20}, .width = 300})) {
            if (ui.button("Default")) ++clicks;
            ui.tooltip("A plain button");
            ui.sameLine();
            if (ui.button("Primary", {.cls = "primary"})) ++clicks;
            ui.sameLine();
            ui.button("Disabled", {.disabled = true});
            ui.label("Clicked " + std::to_string(clicks) + " times", {.cls = "muted"});
            ui.separator();
            ui.checkbox("Enabled", enabled);
            ui.radioButton("Small", size, 0);
            ui.sameLine();
            ui.radioButton("Medium", size, 1);
            ui.sameLine();
            ui.radioButton("Large", size, 2);
            ui.slider("Volume", volume, 0.f, 1.f, "%.2f");
            ui.progress(volume);
            if (ui.header("More", more)) ui.label("Shown while the header is open", {.cls = "muted"});
            ui.inputText("Name", name);
            ui.inputMultiline("##notes", notes, {.width = -1, .height = 64});
            ui.end();
        }

        if (ui.begin("Choose", {.pos = {340, 20}, .width = 300})) {
            ui.combo("Mode", mode, modes);
            ui.colorEdit("Tint", tint);
            ui.listBox("files", file, files, {.height = 84});
            if (ui.treeNode("project", project)) {
                if (ui.treeNode("src", src)) {
                    if (ui.selectable("main.cpp", picked == 0)) picked = 0;
                    if (ui.selectable("window.cpp", picked == 1)) picked = 1;
                    ui.treePop();
                }
                if (ui.selectable("README.md", picked == 2)) picked = 2;
                ui.treePop();
            }
            ui.end();
        }

        if (ui.begin("Layout", {.pos = {660, 20}, .width = 300})) {
            ui.tabBar("layout", tab, tabs);
            if (tab == 0) {
                ui.beginTable({"Name", "Size"}, {2.f, 1.f});
                for (const auto& row : rows) {
                    ui.label(row[0]);
                    ui.nextColumn();
                    ui.label(row[1]);
                    ui.nextColumn();
                }
                ui.endTable();
            } else {
                ui.beginColumns(2);
                ui.button("Left", {.width = -1});
                ui.nextColumn();
                ui.button("Right", {.width = -1});
                ui.nextColumn();
                ui.endColumns();
            }
            ui.end();
        }

        renderer.fill(11, 12, 15, 255);
        backend.draw(ui);
        renderer.show();
    }
}
```

- The value of a widget is a variable of your program: `bool`, `float`, `int`, `Color` or `std::string`.
- `button` returns `true` in the frame in which it is clicked. `.cls = "primary"` selects a style class, and `.disabled = true` disables the widget.
- `radioButton("Small", size, 0)` sets `size` to 0 when clicked. All the buttons of a group use the same variable.
- `slider(label, value, min, max, format)` edits `value`. `progress(fraction)` takes a value from 0 to 1.
- `header(label, open)` toggles `open` when it is clicked and returns it.
- `tooltip` shows a hint for the widget before it. See [Tooltips](window.md#tooltips).
- `listBox`, `combo`, `colorEdit`, `treeNode` and `tabBar` are described below.
- Build it as in [Getting Started](../README.md#getting-started), with this code as `main.cpp`. Pass a font file as the first argument.

## Common options

Most widgets take an options argument.

| Option | Description |
|---|---|
| `cls` | Style classes of the widget. See [Style classes](#style-classes) |
| `width` | `0` is automatic, a positive value is in pixels, a negative value fills the rest of the row |
| `height` | `0` takes the height from the style |
| `disabled` | `true` greys out the widget and ignores the mouse |
| `wrap` | Only for `inputMultiline`. `false` scrolls long lines sideways |

The text after `##` in a label is part of the ID and is not displayed.
Two widgets with the same label in one window need different IDs. Add `##name` to the label, or use `pushId`.

## Widget list

| Function | Description |
|---|---|
| `label(text)` | A line of text |
| `button(label)` | Returns `true` in the frame in which it is clicked |
| `checkbox(label, value)` | Toggles a `bool`. Returns `true` when the value changed |
| `radioButton(label, value, mine)` | Sets the `int` `value` to `mine` when clicked. Returns `true` when the value changed |
| `slider(label, value, min, max, format)` | Edits a `float`. `format` is a printf format, `"%.2f"` by default. Returns `true` when the value changed |
| `progress(fraction)` | A progress bar. `fraction` is from 0 to 1 |
| `header(label, open)` | A row that toggles `open` when clicked, and returns it |
| `separator()` | A horizontal line |
| `selectable(label, selected)` | A row that can be selected. Returns `true` when clicked |
| `listBox(id, selected, items)` | A scrolling list. See [List box](#list-box) |
| `combo(label, selected, items)` | A drop-down list. See [Combo box](#combo-box) |
| `tabBar(id, current, labels)` | A row of tabs. See [Tab bar](#tab-bar) |
| `treeNode(label, open)` and `treePop()` | A node that opens and closes. See [Tree](#tree) |
| `colorEdit(label, color)` | A color swatch with a picker. See [Color picker](#color-picker) |
| `inputText(label, text)` | A one-line text field. See [Text input](usage.md#text-input) |
| `inputMultiline(label, text)` | A multi-line text field. See [Text input](usage.md#text-input) |

## List box

```cpp
std::vector<std::string> names = {"a.txt", "b.txt", "c.txt"};
int selected = -1;
if (ui.listBox("files", selected, names, {.height = 126})) std::printf("%s\n", names[selected].c_str());
```

`listBox` returns `true` when the selection changes.

- Click a list box to focus it. Then `Up`, `Down`, `Home` and `End` move the selection.
- The selected item scrolls into view.
- Without `height`, the list shows six rows.

## Combo box

```cpp
const std::vector<std::string> modes = {"Fast", "Balanced", "Small"};
int mode = 1;
if (ui.combo("Mode", mode, modes)) std::printf("%s\n", modes[mode].c_str());
```

`combo(label, selected, items)` shows the selected item in a field. Clicking the field opens the list below it.
It returns `true` when the selection changed.

- `selected` is an index into `items`. `-1` shows an empty field.
- The list is as wide as the field and scrolls beyond 220 px.
- Choosing an item closes the list. Clicking outside of it, clicking the field again, or pressing `Escape` also closes it.
- The label is drawn to the right of the field. `width` sets the width of the field.

## Tab bar

```cpp
int tab = 0;
ui.tabBar("layout", tab, {"Table", "Columns"});
if (tab == 0) {
    ui.label("The table");
} else {
    ui.label("The columns");
}
```

`tabBar(id, current, labels)` draws the tabs and changes `current` when the user clicks one.
It returns `true` when `current` changed.

- `tabBar` does not hide anything. Show the content of a tab with an `if` on `current`.
- `id` names the bar. The tabs are placed side by side and do not scroll.

## Tree

```cpp
bool open = true;
if (ui.treeNode("src", open)) {
    ui.selectable("main.cpp", false);
    ui.treePop();
}
```

`treeNode(label, open)` toggles `open` when it is clicked and returns it.

- The children are indented. The indent is the `size` of the `tree` rule, 18 px by default.
- Call `treePop()` after the children, and only when `treeNode` returned `true`.
- Nodes can be nested. A node without children is a `selectable`.

## Color picker

```cpp
cx::gui::Color tint = cx::gui::Color::hex(0x5b8cff);
if (ui.colorEdit("Tint", tint)) apply(tint);
```

`colorEdit(label, color)` shows the color in a swatch. Clicking the swatch opens a popup with a picker.
It returns `true` when the color changed.

- The picker has a square for saturation and value, a hue bar and an alpha slider. The hex value below them shows the red, green and blue parts.
- The alpha is the `a` field of `Color`.
- The hue is kept while the saturation or the value is 0.
- `width` sets the width of the swatch. It is 44 px by default.

## Style classes

The built-in themes define these classes. Define your own classes in CSS. See [Styles](usage.md#styles).

| Class | Widget | Look |
|---|---|---|
| `primary` | `button` | Accent color |
| `danger` | `button` | Red |
| `ghost` | `button` | No background until the mouse is over it |
| `muted` | `label` | Dimmed text |
| `heading` | `label` | Larger text |
| `accent` | `label` | Accent color |
