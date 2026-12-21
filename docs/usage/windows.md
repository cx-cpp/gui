[English](windows.md) | [한국어](windows.ko.md)

[Documentation](../index.md) / Usage

# Windows and scrolling

Windows, child regions, list boxes and scrolling.
For developers who build a UI with gui.

## Contents

- [Window](#window)
- [Child regions](#child-regions)
- [List boxes](#list-boxes)
- [Scrolling](#scrolling)

## Window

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

### Resizing

- Drag the bottom-right corner to change the width and the height.
- Drag the right edge to change the width, or the bottom edge to change the height.
- A direction that the user resized keeps its size. The other direction stays automatic.
- The minimum height is the height of the title bar plus 40 px.

### Window info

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
- The look of the scrollbar and the resize grip is set with the `scrollbar` and `grip` rules. See [Styles](styles.md#properties).
