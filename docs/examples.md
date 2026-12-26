# Examples

English | [한국어](examples.ko.md)

- [Building the examples](#building-the-examples)
- [Player](#player)
- [Showcase](#showcase)
- [Memo](#memo)
- [Notepad](#notepad)
- [Empty window](#empty-window)

## Building the examples

```bash
git clone https://github.com/cx-cpp/gui
cd gui
cmake -S . -B build
cmake --build build
```

With MinGW on Windows, add `-G "MinGW Makefiles"` to the first `cmake` command.

| Example | Windows (MinGW) | Linux |
|---|---|---|
| Player | `.\build\examples\player\cx_gui_example_player.exe` | `./build/examples/player/cx_gui_example_player` |
| Showcase | `.\build\examples\showcase\cx_gui_example_showcase.exe` | `./build/examples/showcase/cx_gui_example_showcase` |
| Memo | `.\build\examples\memo\cx_gui_example_memo.exe` | `./build/examples/memo/cx_gui_example_memo` |
| Notepad | `.\build\examples\notepad\cx_gui_example_notepad.exe` | `./build/examples/notepad/cx_gui_example_notepad` |
| Empty window | `.\build\cx_gui_example_window.exe` | `./build/cx_gui_example_window` |

## Player

Music player window with a title bar made of widgets. The example does not play audio.

![Music player example](images/player.png)

| File | Contents |
|---|---|
| [main.cpp](../examples/player/main.cpp) | Title bar, cards, list and sliders |
| [style.css](../examples/player/assets/style.css) | Style of the whole window |

## Showcase

Shows most widgets in one window. The View menu switches between two CSS files.

![Showcase with the dark style](images/showcase-dark.png)

![Showcase with the light style](images/showcase-light.png)

| File | Contents |
|---|---|
| [main.cpp](../examples/showcase/main.cpp) | Widgets, menus and shortcuts |
| [dark.css](../examples/showcase/assets/dark.css) | Dark style |
| [light.css](../examples/showcase/assets/light.css) | Light style |

The two CSS files differ only in the color variables at the top of each file.

## Memo

Adds a note when Enter is pressed in the input or the button is clicked.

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
        std::printf(
            "%s\n%s\n",
            window.error().c_str(),
            renderer.error().c_str()
        );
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
    ui.add(
        column(
            label("Notes: ", count).style("title"),
            row(
                input("Write a note and press Enter", typed, add),
                button("Add", add)
            ),
            scroll(180, label(notes)).style("notes")
        )
    );

    if (!ui.loadStyle("assets/style.css"))
        std::printf("%s\n", ui.styleError().c_str());

    ui.run();
}
```

The `add` callback of the input and the button changes `notes`, `count` and `typed`. The labels and the input are bound to these variables and show the new values without additional code.

[examples/memo/assets/style.css](../examples/memo/assets/style.css)

```css
window {
    padding: 24px;
    background: #f4f6f9;
    color: #1f2937;
    scrollbar-color: #c8ced8 #eef1f5;
}
column { gap: 14px; }
row    { gap: 10px; align-items: stretch; }
.title { font-size: 24px; font-weight: bold; }
.notes {
    align-self: stretch;
    padding: 14px;
    background: white;
    border-radius: 12px;
    line-height: 1.7;
}
input {
    flex-grow: 1;
    padding: 8px 12px;
    background: white;
    border: 1px solid #c8ced8;
    border-radius: 8px;
}
button {
    padding: 8px 16px;
    background: #2563eb;
    color: white;
    border-radius: 8px;
    font-weight: bold;
}
```

## Notepad

A notepad with several windows. Each window is built by one function, and the menu and the text area are found by [id](widgets.md#ids).

[examples/notepad/main.cpp](../examples/notepad/main.cpp), [examples/notepad/assets/style.css](../examples/notepad/assets/style.css)

| Part | Code |
|---|---|
| Structure | `notepadMenu()` and `notepadBody()` return widgets with `.id(...)` and take no arguments |
| Behavior | `notepadWindow(Ui&)` uses `ui.find<TextArea>("editor")` and `ui.on("save", ...)` |
| Values | `textarea(hint, 20)` and `check(text, true)` hold their values. Shared state of one window is kept in `std::shared_ptr` values captured by the callbacks. |
| New window | `ui.openNew()` opens a window with the same title, size and function |
| Closing | `ui.onCloseRequest` with `ui.ask` asks to save changes |
| Menus | `&` in the menu texts gives Alt access keys |

## Empty window

Opens a window without widgets and waits until it is closed. The example uses only `<cx/gui/window.hpp>`.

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
