# Examples

English | [한국어](examples.ko.md)

- [Run the examples](#run-the-examples)
- [Memo](#memo)
- [Empty window](#empty-window)

## Run the examples

```
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
```

With MinGW on Windows, add `-G "MinGW Makefiles"` to the third command.

| Example | Windows (MinGW) | Linux |
|---|---|---|
| Memo | `.\build\cx_gui_example_memo.exe` | `./build/cx_gui_example_memo` |
| Empty window | `.\build\cx_gui_example_window.exe` | `./build/cx_gui_example_window` |

## Memo

Adds a note when Enter or the button is pressed.

![Memo example](images/memo.png)

[examples/memo/main.cpp](../examples/memo/main.cpp)

```cpp
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <string>

using namespace cx::gui;

int main() {
    Window window("Memo", 480, 360);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) {
        std::printf("%s\n%s\n", window.error().c_str(), renderer.error().c_str());
        return 1;
    }

    std::string typed;
    std::string notes;
    int count = 0;

    auto add = [&] {
        if (typed.empty()) return;
        ++count;
        notes += std::to_string(count) + ". " + typed + "\n";
        typed.clear();
    };

    Ui ui(window, renderer);
    ui.add(column(
        style("title", label("Notes: ", count)),
        row(input("Write a note and press Enter", typed, add), button("Add", add)),
        style("notes", scroll(180, label(notes)))));

    if (!ui.loadStyle("assets/style.css"))
        std::printf("%s\n", ui.styleError().c_str());

    ui.run();
}
```

| Step | Code |
|---|---|
| Create the window | `Window`, `Renderer` |
| Check for errors | `ok()`, `error()` |
| Declare the widgets | `ui.add(...)` |
| Load the style | `ui.loadStyle(...)` |
| Run until the window closes | `ui.run()` |

The functions of the input and the button change `notes`, `count` and `typed`.
The labels and the input show the new values without extra code.

[examples/memo/assets/style.css](../examples/memo/assets/style.css)

```css
window { padding: 24px; background: #f4f6f9; color: #1f2937; scrollbar-color: #c8ced8 #eef1f5; }
column { gap: 14px; }
row    { gap: 10px; align-items: stretch; }
.title { font-size: 24px; font-weight: bold; }
.notes { align-self: stretch; padding: 14px; background: white; border-radius: 12px; line-height: 1.7; }
input  { flex-grow: 1; padding: 8px 12px; background: white; border: 1px solid #c8ced8; border-radius: 8px; }
button { padding: 8px 16px; background: #2563eb; color: white; border-radius: 8px; font-weight: bold; }
```

See [Usage](usage.md#widgets) for the widgets and [Style](style.md) for the CSS.

## Empty window

Opens a window without widgets and waits until it closes.

[examples/window.cpp](../examples/window.cpp)

```cpp
#include <cstdio>
#include <cx/gui/window.hpp>

int main() {
    cx::gui::Window window("hello", 480, 300);
    if (!window.ok()) {
        std::fprintf(stderr, "%s\n", window.error().c_str());
        return 1;
    }
    window.waitClose();
}
```
