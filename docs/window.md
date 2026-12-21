[English](window.md) | [한국어](window.ko.md)

[README](../README.md) / Window

# Window

Windows, the menu bar, popups, tooltips, child regions and scrolling.

## Contents

- [Example](#example)
- [Options](#options)
- [Title bar](#title-bar)
- [Resizing](#resizing)
- [Window info](#window-info)
- [Child regions](#child-regions)
- [Scrolling](#scrolling)
- [Menu bar](#menu-bar)
- [Popups](#popups)
- [Tooltips](#tooltips)

## Example

The following program opens an editor window with a menu bar and a popup, a log window that can be closed, and a window without a title bar.
The picture shows the File menu open.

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
    Window window("window", 480, 540);
    if (!window.ok()) return 1;

    Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: window <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(theme::dark());

    sdl::Renderer renderer(window);
    if (!renderer.ok()) return 1;

    bool running = true, show_log = true, wrap = true, grid = false;
    std::string text = "Hello from the editor window.";
    std::vector<std::string> log;
    for (int i = 1; i <= 20; ++i) log.push_back("Log line " + std::to_string(i));

    sdl::Backend backend(window, renderer);
    while (running && !backend.pollEvents(ui).close()) {
        backend.sync(ui);
        ui.newFrame();

        if (ui.begin("Editor", {.pos = {20, 20}, .width = 440, .collapsible = true})) {
            ui.beginMenuBar();
            if (ui.beginMenu("File")) {
                ui.menuItem("New", "Ctrl+N");
                ui.menuItem("Open", "Ctrl+O");
                if (ui.menuItem("Quit", "Ctrl+Q")) running = false;
                ui.endMenu();
            }
            if (ui.beginMenu("View")) {
                if (ui.menuItem("Show log")) show_log = true;
                ui.endMenu();
            }
            ui.endMenuBar();
            ui.inputMultiline("##text", text, {.width = -1, .height = 80});
            if (ui.button("Options")) ui.openPopup("options");
            ui.tooltip("Opens a popup");
            if (ui.beginPopup("options")) {
                ui.checkbox("Word wrap", wrap);
                ui.checkbox("Show grid", grid);
                ui.endPopup();
            }
            ui.end();
        }

        if (ui.begin("Log", {.pos = {20, 250}, .width = 440, .max_height = 220, .open = &show_log})) {
            if (ui.beginChild("lines", {0, 140})) {
                for (const std::string& line : log) ui.selectable(line.c_str(), false);
                ui.endChild();
            }
            ui.end();
        }

        if (ui.begin("Status", {.pos = {20, 480}, .width = 440, .resizable = false, .title_bar = false})) {
            ui.label(wrap ? "Word wrap is on" : "Word wrap is off", {.cls = "muted"});
            ui.end();
        }

        renderer.fill(11, 12, 15, 255);
        backend.draw(ui);
        renderer.show();
    }
}
```

- `ui.begin(title, options)` and `ui.end()` open and close a window. Windows with different titles are different windows.
- `.collapsible = true` adds an arrow to the title bar. Collapsing the window hides its body, and `begin` returns `false`.
- `.open = &show_log` adds a close button. Clicking it sets `show_log` to `false`, and the window stays hidden until the value is `true` again.
- `.title_bar = false` removes the title bar. The Status window uses it.
- `.max_height = 220` limits the height of the Log window. Content beyond it scrolls.
- `beginChild("lines", {0, 140})` is a scrollable region inside the Log window.
- `beginMenuBar()`, `beginMenu("File")` and `menuItem(...)` build the menu bar. See [Menu bar](#menu-bar).
- `openPopup("options")` and `beginPopup("options")` show a popup under the button. See [Popups](#popups).
- `tooltip(text)` shows a hint when the mouse rests on the button. See [Tooltips](#tooltips).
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
| `open` | `nullptr` | Pointer to a `bool`. Adds a close button to the title bar.<br>Clicking it sets the value to `false`. While the value is `false`, the window is hidden and `begin` returns `false` |
| `collapsible` | `false` | Adds an arrow to the title bar that hides and shows the body.<br>`begin` returns `false` while the window is collapsed |
| `title_bar` | `true` | `false` removes the title bar, and with it the title, the close button, the arrow and dragging |

## Title bar

```cpp
bool show = true;
if (ui.begin("Tools", {.open = &show, .collapsible = true})) {
    ui.label("Ready");
    ui.end();
}
```

- `open` adds a close button and `collapsible` adds a collapse arrow. They can be used together or alone.
- Set `show` to `true` again to reopen the window, for example from a checkbox in another window.
- When `begin` returns `false`, do not call `end()`. This is also the case for a collapsed window.
- A window keeps its position, size and scroll offset while it is closed or collapsed.
- A collapsed window shows only its title bar and cannot be resized.
- The close button and the arrow use the `mark` color of the `grip` rule. See [Styles](usage.md#properties).
- Without a title bar, the user cannot move the window, and `movable` has no effect.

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

## Menu bar

```cpp
ui.beginMenuBar();
if (ui.beginMenu("File")) {
    if (ui.menuItem("Quit", "Ctrl+Q")) running = false;
    ui.endMenu();
}
ui.endMenuBar();
```

| Function | Description |
|---|---|
| `beginMenuBar()` | Starts the menu bar, a row that spans the width of the window.<br>It is placed where you call it, usually at the top of the window |
| `beginMenu(label)` | Shows a title in the bar. Returns `true` while its menu is open |
| `menuItem(label, shortcut)` | A row in a menu. Returns `true` when it is clicked, and closes the menu |
| `endMenu()` | Ends a menu. Call it only when `beginMenu` returned `true` |
| `endMenuBar()` | Ends the menu bar |

- Clicking a title opens its menu. While a menu is open, moving the mouse onto another title opens that menu.
- `shortcut` is only drawn at the right edge of the row. It does not register a key.
- `separator()` works inside a menu.
- A menu has one level. It cannot contain another menu.
- The menu bar scrolls with the content of the window.
- The look is set by the `menubar`, `menu` and `item` rules. See [Styles](usage.md#styles).

## Popups

```cpp
if (ui.button("Options")) ui.openPopup("options");
if (ui.beginPopup("options")) {
    ui.checkbox("Word wrap", wrap);
    ui.endPopup();
}
```

| Function | Description |
|---|---|
| `openPopup(id)` | Opens the popup below the last widget |
| `openPopupAt(id, pos)` | Opens the popup at a position, for example `ui.io.mouse_pos` |
| `closePopup()` | Closes the open popup |
| `popupOpen(id)` | Returns `true` while the popup is open |
| `beginPopup(id, options)` | Returns `true` while the popup is open. Call `endPopup()` only then |

| Option | Default | Description |
|---|---|---|
| `width` | `0` | `0` makes the popup as wide as its content, but at least `min_width` |
| `min_width` | `120` | Minimum width in pixels |
| `max_height` | `300` | Maximum height in pixels. The content scrolls beyond it |
| `cls` | `popup` | Style classes of the popup window |

- Only one popup is open at a time. Opening another one closes the first.
- A popup closes when the user clicks outside of it or presses `Escape`.
- A click on the widget that opened the popup does not close it.
- A popup is drawn above all windows.
- The name of a popup does not depend on the window or on `pushId`. Use the same name to open and to begin it.

## Tooltips

```cpp
ui.button("Save");
ui.tooltip("Writes the file");
```

- Call `tooltip(text)` right after the widget it describes.
- The tooltip appears after the mouse has rested on the widget for 0.5 seconds. It disappears when the mouse leaves or a button is pressed.
- It is drawn above all windows next to the mouse and stays inside the screen.
- `itemHovered()` returns `true` while the mouse is over the last widget. Use it to build your own hints.
- The look is set by the `tooltip` rule. See [Styles](usage.md#styles).
