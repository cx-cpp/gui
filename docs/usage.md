# Usage

English | [한국어](usage.ko.md)

- [Add to a project](#add-to-a-project)
- [Window and run](#window-and-run)
- [Widgets](#widgets)
- [Layout](#layout)
- [Title bar](#title-bar)
- [Menus](#menus)
- [Style](#style)
- [Fonts and images](#fonts-and-images)
- [Files](#files)
- [Lifetime and threads](#lifetime-and-threads)
- [Troubleshooting](#troubleshooting)
- [Limitations](#limitations)

## Add to a project

### CMake

```cmake
cmake_minimum_required(VERSION 3.21)
project(myapp LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui
  GIT_TAG main)
FetchContent_MakeAvailable(gui)

add_executable(myapp src/main.cpp)
target_link_libraries(myapp PRIVATE cx::gui)
```

| Option | Default | Effect |
|---|---|---|
| `CX_GUI_FETCH_SDL` | `ON` | Downloads SDL3 when it is not installed |
| `CX_GUI_BUILD_EXAMPLES` | `ON` only for this repository | Builds the examples |
| `CX_GUI_BUILD_TESTS` | `ON` only for this repository | Builds the tests |

### stoke

[stoke](https://github.com/dvdsvds/stoke) 1.3.0 or newer also copies the `assets` folder next to the program.

```
stoke add cx-cpp/gui@main --target cx_gui
```

## Window and run

```cpp
Window window("Title", 480, 320, {.resizable = false});
Renderer renderer(window);
if (!window.ok() || !renderer.ok()) return 1;

Ui ui(window, renderer);
ui.add(column(label("Hello"), button("Quit", [&] { ui.close(); })));
ui.run();
```

| Window option | Default | Effect |
|---|---|---|
| `resizable` | `true` | The user can resize the window |
| `high_dpi` | `true` | Requests a high-resolution drawing surface |
| `fullscreen` | `false` | Fills the screen |
| `borderless` | `false` | Hides the title bar and border |
| `maximized` | `false` | Starts maximized |
| `always_on_top` | `false` | Stays above other windows |
| `transparent` | `false` | Requests a transparent window |

Write the options in the order of the table.

| `Ui` function | Effect |
|---|---|
| `add(widget)` | Adds a widget to the window |
| `setTitleBar(bar)` | Replaces the system title bar |
| `setMenuBar(bar)` | Sets the menu bar |
| `every(milliseconds, function)` | Runs the function at an interval during `run()` |
| `run()` | Runs until the window closes |
| `close()` | Ends `run()` |

`run()` compares the connected variables with the screen after each event.
A variable changed by a widget's function therefore appears immediately.

## Widgets

```cpp
std::string name;
bool agree = false;
int count = 0;

ui.add(column(
    label("Count: ", count),
    button("Add", [&] { ++count; }),
    checkbox("Agree", agree),
    input("Name", name, [&] { ++count; }),
    enabled(agree, button("Send", [&] { name.clear(); })),
    scroll(120, label(name))));
```

| Function | Result |
|---|---|
| `label(parts...)` | Text made of strings, numbers and `bool` values |
| `button(text, function)` | Runs the function when clicked |
| `checkbox(text, bool&)` | Shows and changes the variable |
| `input(hint, std::string&)` | Single-line text input |
| `input(hint, std::string&, function)` | Also runs the function when Enter is pressed |
| `slider(number&, min, max)` | Changes the variable by dragging |
| `slider(number&, min, max, function)` | Also runs the function on each change |
| `progress(number&, min, max)` | Shows the variable as a bar |
| `image(path)` | Shows a PNG or JPEG file |
| `scroll(height, widget)` | Area of a fixed height that scrolls vertically |
| `enabled(bool&, widget)` | Disables the widget while the variable is `false` |
| `style(names, widget)` | Gives the widget names for CSS |

Variables passed to `label` and `image` stay connected.
String literals and temporary values are copied once.

Pressing Enter while a Hangul letter is being composed adds the letter first, then runs the function once.

| Key in an input | Action |
|---|---|
| Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V | Select all, copy, cut, paste |
| Ctrl+Z, Ctrl+Y or Ctrl+Shift+Z | Undo, redo |
| Ctrl+Left, Ctrl+Right | Move by word |
| Home, End | Move to the start or end |
| Shift with a movement key | Select |
| Tab, Shift+Tab | Move to the next or previous input or slider |

### Sliders and time

```cpp
int position = 0;
int length = 222;
float volume = 0.7f;
bool playing = true;

ui.add(column(
    slider(position, 0, length),
    slider(volume, 0, 1),
    progress(position, 0, length)));

ui.every(1000, [&] { if (playing && position < length) ++position; });
```

Variables passed as `min` or `max` stay connected. The value can be any integer or floating-point type.

| Key in a slider | Action |
|---|---|
| Left, Down | Decrease by 5% of the range |
| Right, Up | Increase by 5% of the range |
| Home, End | Move to the minimum or maximum |

The program wakes at each interval of `every`, but redraws only when something on screen changed.
The functions run on the main thread. While the user drags or resizes the window on Windows, they wait.

## Layout

```cpp
ui.add(row(
    column(label("Left"), button("A", [] {})),
    column(label("Right"), button("B", [] {}))));
```

| Function | Direction |
|---|---|
| `column(widgets...)` | Top to bottom |
| `row(widgets...)` | Left to right |

Sizes, gaps and alignment are set with [CSS](style.md#layout-properties).

## Title bar

```cpp
std::string search;

ui.setTitleBar(titleBar(
    image("assets/logo.png"),
    label("My app"),
    input("Search", search)));
```

| Code | Title bar |
|---|---|
| No `setTitleBar` | Title bar of the system |
| `setTitleBar(titleBar())` | Built-in title bar with the window title |
| `setTitleBar(titleBar(widgets...))` | Title bar with your widgets |
| `setTitleBar(nullptr)` | Back to the title bar of the system |

The minimize, maximize and close buttons are added on the right.
Without `resizable`, there is no maximize button.

Dragging an empty part or a label moves the window. Dragging an edge resizes it.

```css
titlebar { height: 40px; background: #12151c; color: white; }
titlebutton:hover { background: #2a3140; }
titlebutton.close:hover { background: #d8452e; }
```

| Selector | Target |
|---|---|
| `titlebar` | The whole bar |
| `titlebutton` | All three window buttons |
| `.minimize` `.maximize` `.close` | One window button |

The corners and the shadow of the window are set in the `window` rule.

| Rule | Window |
|---|---|
| `border-radius` not set | Round corners |
| `border-radius: 0` | Square corners |
| `border-radius: 4px` or less | Slightly round corners |
| `border-radius` above `4px` | Round corners |
| `box-shadow` not set | Shadow |
| `box-shadow: none` | No shadow |

Windows draws both, so other sizes and shadow colors are not used.
Round corners need Windows 11. Linux and macOS ignore these rules.

## Menus

```cpp
bool dark = false;
std::vector<std::string> recent{"a.txt", "b.txt"};
std::string opened;

ui.setMenuBar(menuBar(
    menu("File",
         item("New", "Ctrl+N", [&] { opened.clear(); }),
         menu("Recent", items(recent, [&](const std::string& path) { opened = path; })),
         separator(),
         item("Quit", [&] { ui.close(); })),
    menu("View", check("Dark", "Ctrl+D", dark))));
```

| Function | Result |
|---|---|
| `menu(title, entries...)` | Menu, or a submenu when placed inside a menu |
| `item(text, function)` | Entry that runs a function |
| `item(text, shortcut, function)` | Entry with a shortcut |
| `check(text, bool&)` | Entry that switches a variable |
| `check(text, shortcut, bool&)` | Switch entry with a shortcut |
| `items(std::vector<std::string>&, function)` | One entry for each string in the list |
| `separator()` | Dividing line |

A shortcut is `Ctrl`, `Shift` or `Alt` joined with a key by `+`.
On macOS, the Command key works as `Ctrl`.

## Style

```cpp
if (!ui.watchStyle("assets/style.css"))
    std::printf("%s\n", ui.styleError().c_str());
```

| Function | Effect |
|---|---|
| `setStyle(css)` | Uses CSS text |
| `loadStyle(path)` | Reads a CSS file once |
| `watchStyle(path)` | Reads the file again whenever it is saved |
| `styleError()` | Returns the errors with line numbers |

The first three functions return `false` when there is an error. Rules without errors still apply.

`watchStyle` checks the file about every 500 ms. The other two functions add no periodic work.

See [Style](style.md) for the supported CSS.

## Fonts and images

```cpp
Font font;
Font bold;
if (!font.load("assets/font.ttf") || !bold.load("assets/font-bold.ttf")) return 1;

Ui ui(window, renderer);
ui.setFont(font, 16);
ui.setBoldFont(bold);
```

Without `setFont`, `run()` uses a font installed on the system.

| System | First choice |
|---|---|
| Windows | Malgun Gothic |
| macOS | Apple SD Gothic Neo |
| Linux | Noto Sans KR |

When no bold font is available, bold text is drawn twice with a small offset.

`image(path)` uses the size of the picture. Set `width`, `height` and `object-fit` in CSS to change it.

## Files

Relative paths for styles, images and fonts are searched in this order.

| Order | Folder |
|---|---|
| 1 | Folder of the CSS file, for `url()` in CSS only |
| 2 | Current folder |
| 3 | Folder of the program |

Keep the `assets` folder next to the program when you share it.

Paths are UTF-8.

## Lifetime and threads

| Object | Rule |
|---|---|
| Widgets | Owned by the `Ui` after `add` or `setMenuBar` |
| Connected variables | Must live longer than the `Ui` |
| `Window`, `Renderer`, `Font` | Must live longer than the `Ui` |

Declare the variables, the window, the renderer and the fonts before the `Ui`.

Use every object on the main thread. The library does not lock connected variables.

Creation and file errors are reported by `ok()`, `error()`, `styleError()` and return values.

## Troubleshooting

### Build errors

| Problem | Solution |
|---|---|
| CMake looks for Visual Studio or NMake on Windows | With MinGW, add `-G "MinGW Makefiles"` |
| `SDL3 was not found` | Install SDL3 or set `CX_GUI_FETCH_SDL=ON` |
| SDL3 reports missing X11 or Wayland on Linux | Install the [development packages](https://wiki.libsdl.org/SDL3/README-linux) |
| `cannot open output file` | Close the running program and build again |

### Problems while running

| Problem | Solution |
|---|---|
| The style does not appear | Print `ui.styleError()` and check that `assets` is next to the program |
| Text does not appear | Load a font file with `setFont` |
| Korean text in the source is broken | Save the source file as UTF-8 |
| A console window opens on Windows | Set the `WIN32_EXECUTABLE` property, as in [gui-template](https://github.com/cx-cpp/gui-template) |

When you report a problem, include the operating system, the compiler version, the CMake version and the full message.

## Limitations

| Area | Not supported |
|---|---|
| Text input | Multiple lines, password fields |
| Text | Several font families, italics, colors inside one label |
| Scroll | Horizontal scrolling, following new content automatically |
| Keyboard | Moving to buttons, checkboxes and menus with Tab |
| Widgets | Combo boxes, vertical sliders, tables, tabs, tooltips |
| Images | Formats other than PNG and JPEG, photo rotation data, animation |
| CSS | See [Unsupported CSS](style.md#unsupported-css) |
| Accessibility | Screen readers |
