# Usage

English | [한국어](usage.ko.md)

This guide covers adding the library to a project and the structure of a program. Widget functions are described in [Widgets](widgets.md), and CSS in [Style](style.md).

- [Add to a project](#add-to-a-project)
- [Program structure](#program-structure)
- [Window options](#window-options)
- [Multiple windows](#multiple-windows)
- [Components](#components)
- [Closing a window](#closing-a-window)
- [Layout](#layout)
- [Fonts and images](#fonts-and-images)
- [File paths](#file-paths)
- [Text files](#text-files)
- [Timer](#timer)
- [Lifetime and threads](#lifetime-and-threads)
- [Platform differences](#platform-differences)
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
| `CX_GUI_BUILD_EXAMPLES` | `ON` only when this repository is the top-level project | Builds the examples |
| `CX_GUI_BUILD_TESTS` | `ON` only when this repository is the top-level project | Builds the tests |

The build produces the static library `cx_gui` with the alias `cx::gui`. There is no install step. Link the target from the same CMake build.

### stoke

[stoke](https://github.com/dvdsvds/stoke) is a C/C++ package manager and build tool. It creates CMake projects, adds libraries from GitHub repositories, and builds and runs the result.

1. Install stoke as described in its [README](https://github.com/dvdsvds/stoke#installation).

   | System | Installation |
   |---|---|
   | Windows | Run `stoke-setup-X.Y.Z.exe` from the [latest release](https://github.com/dvdsvds/stoke/releases/latest) and select **Add stoke to PATH environment variable** |
   | macOS, Linux | Download the `.tar.gz` file for the system from the [latest release](https://github.com/dvdsvds/stoke/releases/latest) and run the following commands in the download folder |

   ```bash
   mkdir -p ~/.local/share
   tar xzf stoke-*.tar.gz -C ~/.local/share
   echo 'export PATH="$HOME/.local/share/stoke:$PATH"' >> ~/.bashrc
   ```

   stoke also requires CMake, a C++ compiler and Git. This library requires CMake 3.21 or newer. Open a new terminal and check the installation with `stoke --version`.

2. Create a project and add the library.

   ```bash
   stoke init myapp
   cd myapp
   stoke add cx-cpp/gui@main --target cx_gui
   ```

   `stoke init` creates a C++20 CMake project with `src/main.cpp`. `stoke add` downloads this repository, builds it with the project and links it. `--target cx_gui` names the library target to link.

   | After `@` | `stoke update` behavior |
   |---|---|
   | `main` or another branch | Moves to the newest commit of the branch |
   | Tag | Moves to a newer tag of the same form |
   | Commit hash | Stays at the commit |

   `stoke.lock` records the commit in use.

3. Replace `src/main.cpp`.

   ```cpp
   #include <cx/gui/ui.hpp>

   using namespace cx::gui;

   int main() {
       Window window("myapp", 360, 200);
       Renderer renderer(window);
       if (!window.ok() || !renderer.ok()) return 1;

       int count = 0;
       Ui ui(window, renderer);
       ui.add(
           column(
               label("Count: ", count),
               button("Add", [&] { ++count; }).icon("plus")
           )
       );
       ui.loadStyle("assets/style.css");
       ui.run();
   }
   ```

4. Create `assets/style.css` in the project folder, next to `src/`.

   ```css
   window { padding: 24px; }
   button { background: #3b6cf6; color: white; border: none; }
   ```

   stoke 1.3.0 and newer copy `assets/` next to the program on every build, for example to `.stoke/build/debug/assets/style.css`. The library searches the current folder and then the folder of the program, so both locations work. Older versions of stoke do not copy `assets/`, and the program finds the file only when it runs from the project folder.

5. Build and run.

   ```bash
   stoke build
   stoke run
   ```

   The first build also compiles SDL3. Build output is written to `.stoke/build/`. `stoke watch` rebuilds and restarts the program when a file changes.

## Program structure

```cpp
#include <cx/gui/ui.hpp>

using namespace cx::gui;

int main() {
    Window window("Title", 480, 320);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) return 1;

    int count = 0;
    Ui ui(window, renderer);
    ui.add(
        column(
            label("Count: ", count),
            button("Add", [&] { ++count; }),
            button("Quit", [&] { ui.close(); })
        )
    );
    ui.loadStyle("assets/style.css");
    ui.run();
}
```

| Step | Code |
|---|---|
| Create the window | `Window window(title, width, height, options)` |
| Create the renderer | `Renderer renderer(window)` |
| Check for errors | `window.ok()`, `renderer.ok()`, `window.error()`, `renderer.error()` |
| Create the UI | `Ui ui(window, renderer)` |
| Add widgets | `ui.add(...)`, `setTitleBar`, `setMenuBar`, `setStatusBar` |
| Apply a style | `setStyle`, `loadStyle` or `watchStyle` |
| Run | `ui.run()` returns when the window closes or `ui.close()` is called |
| Clean up | Objects are destroyed in reverse order at the end of `main` |

A bound variable changed in a callback is shown on the screen immediately.

## Window options

```cpp
Window window("Title", 480, 320, {.resizable = false});
```

| `WindowOptions` member | Default | Effect |
|---|---|---|
| `resizable` | `true` | The user can resize the window |
| `high_dpi` | `true` | Requests a high-resolution drawing surface |
| `fullscreen` | `false` | Fills the screen |
| `borderless` | `false` | Hides the title bar and border |
| `maximized` | `false` | Starts maximized |
| `always_on_top` | `false` | Stays above other windows |
| `transparent` | `false` | Requests a transparent window |
| `parent` | `nullptr` | `Ui` of the owner window. The window stays above the owner. |
| `modal` | `false` | With `parent`, the owner does not take input while the window is open |

Designated initializers must follow the order of the table.

Without `App`, the operating system destroys a window together with its owner. Declare the owner `Window` before the window that uses it as `parent`, so that it is destroyed later. How `modal` blocks the owner without `App` depends on the operating system.

## Multiple windows

```cpp
#include <cx/gui/ui.hpp>

using namespace cx::gui;

int main() {
    App app;
    Ui& main = app.open("Memo", 760, 480);
    main.setMenuBar(
        menuBar(
            menu(
                "File",
                item("New Window").onClick([&] {
                    Ui& other = app.open("Memo", 760, 480);
                    other.add(label("New window"));
                }),
                item("Close Window").onClick([&] { main.close(); })
            )
        )
    );
    main.add(label("First window"));
    app.run();
}
```

`App` runs several windows in one loop. A program with one window can use `Window`, `Renderer` and `Ui` with `ui.run()` as before.

| Function | Description |
|---|---|
| `Ui& App::open(const std::string& title, int width, int height, const WindowOptions& options = {})` | Opens a window and returns its `Ui`. Can be called before `run()` or from a callback. |
| `Ui& App::open(title, width, height, build)`, `Ui& App::open(title, width, height, options, build)` | Opens a window, calls `build(ui)` with its `Ui`, and returns the `Ui`. `build` is `std::function<void(Ui&)>`. |
| `App& Ui::app() const` | The `App` that opened the window. Throws `std::logic_error` for a `Ui` that `App::open` did not create. |
| `bool Ui::openNew()` | Opens another window with the title, size, options and build function that `App::open` used for this window. A window opened without a build function opens an empty window. Returns `false` and does nothing for a `Ui` that `App::open` did not create. |
| `App()`, `App(std::string title, int width, int height)` | Creates the app. The title and size are used for the window that `run()` opens when none is open. |
| `bool App::loadStyle(const std::string& path)`, `bool App::watchStyle(const std::string& path)` | Applies one [style](style.md#loading-a-style) to every window of the app, including windows opened later. Returns `false` when a window has a style error. Before any window is open, returns `true`. |
| `const std::string& App::styleError() const` | Style errors of the first open window, one per line |
| `void App::run()` | Processes the events of every window. Returns when the last window closes or `quit()` is called. |
| `void App::quit()` | Closes every window |
| `std::size_t App::windows() const` | Number of open windows |
| `const std::string& App::error() const` | Reason the last window could not be opened |
| `void Ui::onClose(std::function<void()> callback)` | Called once when the window closes. Also called by `ui.run()` without `App`. |

| Item | Rule |
|---|---|
| Closing a window | The close button, `ui.close()` and a close request from the system close one window. The window is removed after the current event and its callbacks have finished. |
| Closing a parent | Windows opened with `parent` close with the parent. Their `onClose` callbacks are called before the callback of the parent. |
| Closing the program | `App::run()` returns when no window is open. A quit request from the system, such as Ctrl+C in the console, closes every window. |
| `Ui&` | Valid until the `onClose` callback of the window returns |
| Bound variables | Must stay alive until the `onClose` callback of the window returns. They can be destroyed in the callback. |
| Failed window | `open` returns a closed `Ui`. `error()` returns the reason, and the `onClose` callback is not called. |
| Fonts | Windows without `setFont` share one system font |
| Position | A new window opens 32 px right of and below the window opened last. A window with `parent` opens at the center of the parent. |
| `ui.run()` | On a `Ui` returned by `open`, calls `App::run()` |
| Mixing | Do not run a `Window` with `ui.run()` while an `App` has open windows |
| Threads | Use `App` on the main thread only |

```cpp
bool done = false;
Ui& settings = app.open(
    "Settings",
    360,
    240,
    {.resizable = false, .parent = &main, .modal = true}
);
settings.add(button("OK", [&] { settings.close(); }));
settings.onClose([&] { done = true; });
```

| `WindowOptions` member | Effect with `App` |
|---|---|
| `parent` | The window stays above the parent and closes when the parent closes |
| `modal` | With `parent`, the parent ignores mouse and keyboard input until the window closes. A click on the parent brings the window to the front. |

A function that builds one window can open more windows of the same kind. Each window keeps its own widgets, [values](widgets.md#widgets-that-hold-their-value) and [ids](widgets.md#ids).

```cpp
#include <cx/gui/ui.hpp>

using namespace cx::gui;

void notepadWindow(Ui& ui) {
    ui.setMenuBar(
        menuBar(
            menu(
                "File",
                item("New Window").id("new-window").shortcut("Ctrl+Shift+N")
            )
        )
    );
    ui.add(textarea("Text").id("editor"));
    ui.on("new-window", [&ui] { ui.openNew(); });
}

int main() {
    App app;
    app.open("Notepad", 900, 600, notepadWindow);
    app.run();
}
```

## Components

```cpp
// include/menubar/menubar.hpp
#pragma once
#include <cx/gui/ui.hpp>

cx::gui::Component menubar();
```

```cpp
// src/menubar/menubar.cpp
#include "menubar/menubar.hpp"

using namespace cx::gui;

Component menubar() {
    return Component(
        [] {
            return menuBar(
                menu(
                    "File",
                    item("New Window").id("new-window").shortcut("Ctrl+Shift+N"),
                    item("Exit").id("exit")
                )
            );
        },
        [](Ui& ui) {
            ui.on("new-window", [&ui] { ui.openNew(); });
            ui.on("exit", [&ui] { ui.close(); });
        }
    );
}
```

```cpp
// src/main.cpp
#include "menubar/menubar.hpp"

int main() {
    cx::gui::App notepad("Notepad", 1280, 720);
    notepad.watchStyle("style/style.css");
    notepad.add(menubar());
    notepad.run();
}
```

A component is one part of a window, such as the menu bar, with its own behavior. It can be defined in its own file.

| Function | Description |
|---|---|
| `Component(std::function<NodePtr()> make, std::function<void(Ui&)> behave = nullptr)` | `make` creates the widgets of the part. `behave` attaches its behavior, usually with [`ui.on`](widgets.md#ids). |
| `void App::add(const Component& component)` | Attaches the component to every window of the app, including windows opened later |
| `void Component::attach(Ui& ui) const` | Attaches the component to one window |

| Item | Rule |
|---|---|
| Place | A `menuBar` goes to the menu bar, a `titleBar` to the title bar, a `statusbar` to the status bar, and any other widget is added to the window content |
| Order | For each window, `make` runs, the widgets are placed, then `behave` runs. Components are attached in the order of `add`, before the build function of `App::open`. |
| Windows | Windows opened with `parent` get no components |
| Default window | `App::run()` opens one window when none has been opened, with the title and size given to the `App` constructor. `App()` uses the file name of the program without the extension and 960 × 640. |
| Lifetime | The component is copied. Variables captured by `make` and `behave` must stay alive while windows are opened. |

## Closing a window

```cpp
bool changed = false;
ui.onCloseRequest([&] {
    if (!changed) return true;
    ui.ask("Save changes?", {"Save", "Don't save", "Cancel"}, [&](int picked) {
        if (picked == 2) return;
        changed = false;
        ui.close();
    });
    return false;
});
```

| Function | Description |
|---|---|
| `void Ui::onCloseRequest(std::function<bool()> callback)` | Called before the window closes. `true` closes the window, `false` keeps it open. |

| Item | Rule |
|---|---|
| Requests | The close button, Alt+F4, `ui.close()`, `App::quit()` and a quit request from the system |
| Closing later | Return `false`, change the state, and call `ui.close()` again. The callback is called again and decides with the new state. |
| Inside the callback | A `ui.close()` call inside the callback is ignored |
| Message box | While an [`ask`](widgets.md#ask) box is open, the close button, Alt+F4 and a quit request from the system are ignored. `ui.close()` and `App::quit()` still call the callback. |
| `App::quit()` | Asks each window. Windows that return `false` stay open, and `App::run()` keeps running. |
| Owned windows | A window opened with `parent` closes with its parent without calling its own callback |
| `onClose` | Called after the window has closed. It cannot keep the window open. |

## Layout

```cpp
ui.add(
    row(
        column(
            label("Left"),
            button("A", [] {})
        ),
        column(
            label("Right"),
            button("B", [] {})
        )
    )
);
```

`column` arranges widgets from top to bottom, and `row` from left to right. Size, gap and alignment are set with the [layout properties](style.md#layout-properties).

## Fonts and images

```cpp
Font font;
Font bold;
if (!font.load("assets/font.ttf") || !bold.load("assets/font-bold.ttf")) {
    return 1;
}

Ui ui(window, renderer);
ui.setFont(font, 16);
ui.setBoldFont(bold);
```

| Function | Description |
|---|---|
| `bool Font::load(const std::string& path)` | Loads a `.ttf` or `.ttc` file. Returns `false` on failure. |
| `void Ui::setFont(const Font& font, int size = 16)` | Sets the font and the size in px |
| `void Ui::setBoldFont(const Font& font)` | Sets the font used for bold text |

Without `setFont`, `run()` loads a system font.

| System | First choice |
|---|---|
| Windows | Malgun Gothic |
| macOS | Apple SD Gothic Neo |
| Linux | Noto Sans KR |

Without a bold font, bold text is drawn twice with a small offset.

## File paths

Relative paths of styles, images, icons and fonts are searched in this order.

| Order | Folder |
|---|---|
| 1 | Folder of the CSS file, for `url()` in CSS only |
| 2 | Current folder |
| 3 | Folder of the program |

When distributing a program, place the `assets` folder next to the executable.

Paths are UTF-8.

## Text files

```cpp
std::string text;
if (!readText("notes/메모.txt", text)) std::printf("Cannot open the file\n");
text += "\nnew line";
if (!writeText("notes/메모.txt", text)) std::printf("Cannot save the file\n");
writeText("notes/unix.txt", text, LineEnd::LF);
```

| Function | Description |
|---|---|
| `bool readText(const std::string& path, std::string& out)` | Reads the whole file into `out`. Removes a UTF-8 byte order mark at the start and converts `\r\n` and `\r` to `\n`. Returns `false` when the file cannot be read, and `out` is not changed. |
| `bool writeText(const std::string& path, const std::string& text)` | Writes the text with the line end of the platform: `\r\n` on Windows and `\n` on other systems |
| `bool writeText(const std::string& path, const std::string& text, LineEnd end)` | Writes with `LineEnd::CRLF` or `LineEnd::LF`. Returns `false` when the file cannot be written. |

| Item | Rule |
|---|---|
| Paths | UTF-8, relative to the current folder. The text file functions do not search the program folder. |
| Encoding | The text is stored as it is, without a byte order mark. The functions do not check that it is valid UTF-8. |
| Line ends | `writeText` converts `\r\n`, `\r` and `\n` in the text to the chosen line end |
| Saving | `writeText` writes a temporary file in the same folder and then replaces the target, so a failed write does not damage an existing file |
| Threads | The functions do not use `Ui` and can be called from any thread |

## Timer

```cpp
int seconds = 0;
ui.add(label("Seconds: ", seconds));
ui.every(1000, [&] { ++seconds; });
```

`ui.every(milliseconds, callback)` calls the callback at the given interval.

The callback runs on the main thread, so it can change bound variables directly.

On Windows, the callback is not called while the user drags or resizes the window.

## Lifetime and threads

| Object | Rule |
|---|---|
| Widgets | Owned by the `Ui` after `add`, `setTitleBar`, `setMenuBar` or `setStatusBar` |
| Bound variables | Must outlive the `Ui` |
| `Window`, `Renderer`, `Font` | Must outlive the `Ui` |
| Lists passed by reference | `combo`, `list`, `table` and `tree` keep a reference. The list must outlive the `Ui`. |

Declare the variables, the window, the renderer and the fonts before the `Ui`.

Use every object on the main thread only. Bound variables are not locked. File dialog callbacks also run on the main thread.

```cpp
int progress = 0;
ui.add(label("Progress: ", progress, "%"));
std::thread worker([post = ui.poster(), &progress] {
    for (int i = 1; i <= 100; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        post([&progress, i] { progress = i; });
    }
});
ui.run();
worker.join();
```

| Function | Description |
|---|---|
| `void Ui::post(std::function<void()> callback)` | Runs the callback on the main thread before the next frame. Can be called from any thread. |
| `Poster Ui::poster() const` | Returns a copyable object that posts to the window. `bool Poster::operator()(callback)` posts and returns `false` when the window has closed. `explicit operator bool` is `false` after the window has closed. |

| Item | Rule |
|---|---|
| Order | Callbacks run in the order they were posted |
| Waking | Posting wakes the event loop. The callback runs without other input. |
| Closed window | Callbacks posted after the window has closed, and callbacks that have not run when it closes, are discarded without being called |
| `ui.post` and `Poster` | `ui.post` needs the `Ui` to exist. A thread that may outlive the window uses a copy of `ui.poster()`, which stays safe after the `Ui` is destroyed. |
| Lifetime | Variables used by a callback must stay alive until it runs or the window closes |

Errors are reported through `ok()`, `error()`, `styleError()`, `iconError()`, `idError()` and return values. Only `Ui::app()` throws an exception.

## Platform differences

| Area | Windows | Linux | macOS |
|---|---|---|---|
| Window corners and shadow from [CSS](style.md#window) | Windows 11 | Ignored | Ignored |
| File dialogs | System dialog | XDG desktop portal or `zenity` | Not tested |
| Default font | Malgun Gothic | Noto Sans KR | Apple SD Gothic Neo |
| `Ctrl` in shortcuts | Ctrl | Ctrl | Command |
| Default line end of `writeText` | `\r\n` | `\n` | `\n` |

## Troubleshooting

### Build errors

| Problem | Solution |
|---|---|
| CMake looks for Visual Studio or NMake on Windows | With MinGW, add `-G "MinGW Makefiles"` |
| `SDL3 was not found` | Install SDL3 or set `CX_GUI_FETCH_SDL=ON` |
| SDL3 reports missing X11 or Wayland on Linux | Install the [development packages](https://wiki.libsdl.org/SDL3/README-linux) |
| `cannot open output file` | Close the running program and build again |
| `static_assert` message from a widget function | An argument has the wrong type. The message lists the expected arguments. |

### Runtime errors

| Problem | Solution |
|---|---|
| The style is not applied | Print `ui.styleError()` and check that `assets` is next to the program |
| Text is not shown | Load a font file with `setFont` |
| Korean text in the source is garbled | Save the source file as UTF-8 |
| A console window opens on Windows | Set the `WIN32_EXECUTABLE` target property, as in [gui-template](https://github.com/cx-cpp/gui-template) |
| A file dialog returns an empty path immediately on Linux | Install `xdg-desktop-portal` or `zenity` |
| A widget does not change after the variable changed | The value was passed as a temporary and copied. Pass the variable itself. |
| The program crashes after a list was changed | A list passed by reference was destroyed before the `Ui` |

When reporting a problem, include the operating system, the compiler version, the CMake version and the full error message.

## Limitations

| Area | Not supported |
|---|---|
| Text input | Password fields |
| Text | Multiple font families, italics, multiple colors in one label |
| Scroll | Horizontal scrolling, automatic scrolling to new content |
| Table | Horizontal scrolling, multiple selection, cell editing |
| List, table, tree | Type-to-find for characters other than `a`–`z` and `0`–`9` |
| Spin | Repeat while a step button is held |
| Toggle | Animation of the thumb |
| Tabs | Tabs on the side or bottom, reordering tabs by dragging |
| Menus | Arrow-key navigation inside a menu, Tab focus on the menu bar |
| Widgets | Vertical slider, color picker, date picker |
| Images | Formats other than PNG and JPEG, EXIF orientation, animation |
| Icons | Text, images and multiple colors inside an SVG icon. Gradients are drawn in a single color. |
| CSS | Items listed in [Unsupported CSS](style.md#unsupported-css) |
| Accessibility | Screen readers |
