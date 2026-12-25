# Usage

English | [한국어](usage.ko.md)

- [Add to a project](#add-to-a-project)
- [Program flow](#program-flow)
- [Window options](#window-options)
- [Layout](#layout)
- [Title bar](#title-bar)
- [Style](#style)
- [Fonts and images](#fonts-and-images)
- [Files](#files)
- [Time and redrawing](#time-and-redrawing)
- [Lifetime and threads](#lifetime-and-threads)
- [Platform differences](#platform-differences)
- [Troubleshooting](#troubleshooting)
- [Limitations](#limitations)

Each widget is described in [Widgets](widgets.md).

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

The build makes the static library `cx_gui` with the alias `cx::gui`. There is no install step. Link it from the same CMake build, as above.

### stoke

[stoke](https://github.com/dvdsvds/stoke) is a C/C++ package manager and build tool. It creates a CMake project, adds libraries from GitHub repositories, and builds and runs the result.

1. Install stoke as its [README](https://github.com/dvdsvds/stoke#installation) describes.

   | System | Installation |
   |---|---|
   | Windows | Run `stoke-setup-X.Y.Z.exe` from the [latest release](https://github.com/dvdsvds/stoke/releases/latest) and select **Add stoke to PATH environment variable** |
   | macOS, Linux | Download the `.tar.gz` file for your system from the [latest release](https://github.com/dvdsvds/stoke/releases/latest) and run the commands below in the download folder |

   ```
   mkdir -p ~/.local/share
   tar xzf stoke-*.tar.gz -C ~/.local/share
   echo 'export PATH="$HOME/.local/share/stoke:$PATH"' >> ~/.bashrc
   ```

   stoke also needs CMake, a compiler and Git. This library needs CMake 3.21 or newer. Open a new terminal and check the installation with `stoke --version`.

2. Create a project and add the library.

   ```
   stoke init myapp
   cd myapp
   stoke add cx-cpp/gui@main --target cx_gui
   ```

   `stoke init` creates a C++20 CMake project with `src/main.cpp`. `stoke add` downloads this repository, builds it with your project and links it. `--target cx_gui` names the library target to link.

   | After `@` | Result |
   |---|---|
   | `main` or another branch | `stoke update` moves it to the newest commit of the branch |
   | A tag | `stoke update` moves it to a newer tag of the same form |
   | A commit hash | Stays at that commit |

   `stoke.lock` records the commit that is used.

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
       ui.add(column(label("Count: ", count),
                     button("Add", [&] { ++count; }).icon("plus")));
       ui.loadStyle("assets/style.css");
       ui.run();
   }
   ```

4. Create `assets/style.css` in the project folder, next to `src/`.

   ```css
   window { padding: 24px; }
   button { background: #3b6cf6; color: white; border: none; }
   ```

   stoke 1.3.0 or newer copies `assets/` next to the program in every build, for example to `.stoke/build/debug/assets/style.css`. This library looks for `assets/style.css` in the current folder and then in the folder of the program, so both places work. Older stoke versions do not copy `assets/`. The program then finds `assets/style.css` only when it runs from the project folder.

5. Build and run.

   ```
   stoke build
   stoke run
   ```

   The first build also compiles SDL3. Build results are in `.stoke/build/`. `stoke watch` builds and runs again when a file changes.

## Program flow

```cpp
#include <cx/gui/ui.hpp>

using namespace cx::gui;

int main() {
    Window window("Title", 480, 320);
    Renderer renderer(window);
    if (!window.ok() || !renderer.ok()) return 1;

    int count = 0;
    Ui ui(window, renderer);
    ui.add(column(label("Count: ", count),
                  button("Add", [&] { ++count; }),
                  button("Quit", [&] { ui.close(); })));
    ui.loadStyle("assets/style.css");
    ui.run();
}
```

| Step | Code |
|---|---|
| Create the window | `Window window(title, width, height, options)` |
| Create the renderer | `Renderer renderer(window)` |
| Check errors | `window.ok()`, `renderer.ok()`, `window.error()`, `renderer.error()` |
| Create the UI | `Ui ui(window, renderer)` |
| Add widgets | `ui.add(...)`, `setTitleBar`, `setMenuBar`, `setStatusBar` |
| Set the look | `setStyle`, `loadStyle` or `watchStyle` |
| Run | `ui.run()` returns when the window closes or `ui.close()` is called |
| End | Objects are destroyed in reverse order at the end of `main` |

`run()` compares the connected variables with the screen after each event.

A variable changed by a widget's function therefore appears immediately.

## Window options

```cpp
Window window("Title", 480, 320, {.resizable = false});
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

## Layout

```cpp
ui.add(row(
    column(
        label("Left"),
        button("A", [] {})),
    column(
        label("Right"),
        button("B", [] {}))));
```

`column` places widgets from top to bottom and `row` from left to right. Sizes, gaps and alignment are set with [CSS](style.md#layout-properties).

## Title bar

The functions are in [Widgets](widgets.md#title-bar).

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

## Style

```cpp
if (!ui.watchStyle("assets/style.css"))
    std::printf("%s\n", ui.styleError().c_str());
```

| Function | Effect |
|---|---|
| `setStyle(css)` | Uses CSS text |
| `loadStyle(path)` | Reads a CSS file once |
| `watchStyle(path)` | Reads the file again whenever it or a file it imports is saved |
| `styleError()` | Returns the errors with line numbers |

The first three functions return `false` when there is an error. Rules without errors still apply.

Every widget already has a light look from a built-in style. Your CSS is applied on top of it. See [Style](style.md#built-in-style).

A CSS file can read other CSS files with `@import`. See [Splitting into files](style.md#splitting-into-files).

`watchStyle` checks the file and its imported files about every 500 ms. The other two functions add no periodic work.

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

Paths are UTF-8. File dialogs are described in [Widgets](widgets.md#file-dialogs).

## Time and redrawing

```cpp
int position = 0;
bool playing = true;
ui.every(1000, [&] { if (playing && position < 222) ++position; });
```

| Item | Rule |
|---|---|
| Redrawing | Only when something on screen changed. The program sleeps while nothing happens. |
| `every` | The program wakes at each interval and runs the function on the main thread |
| Transitions | The window is redrawn continuously only while a CSS transition runs |
| Tooltips and toasts | The program wakes once when a tooltip is due or a toast expires |

While the user drags or resizes the window on Windows, the functions of `every` wait.

## Lifetime and threads

| Object | Rule |
|---|---|
| Widgets | Owned by the `Ui` after `add`, `setTitleBar`, `setMenuBar` or `setStatusBar` |
| Connected variables | Must live longer than the `Ui` |
| `Window`, `Renderer`, `Font` | Must live longer than the `Ui` |
| Lists given by reference | `combo`, `list`, `table` and `tree` keep a reference. The list must live longer than the `Ui`. |

Declare the variables, the window, the renderer and the fonts before the `Ui`.

Use every object on the main thread. The library does not lock connected variables. The result functions of file dialogs also run on the main thread.

Creation and file errors are reported by `ok()`, `error()`, `styleError()` and return values. The library does not throw exceptions.

## Platform differences

| Area | Windows | Linux | macOS |
|---|---|---|---|
| Window corners and shadow from CSS | Windows 11 | Ignored | Ignored |
| File dialogs | Dialog of the system | XDG desktop portal or `zenity` | Not tested |
| Default font | Malgun Gothic | Noto Sans KR | Apple SD Gothic Neo |
| Shortcut key `Ctrl` | Ctrl | Ctrl | Command |

## Troubleshooting

### Build errors

| Problem | Solution |
|---|---|
| CMake looks for Visual Studio or NMake on Windows | With MinGW, add `-G "MinGW Makefiles"` |
| `SDL3 was not found` | Install SDL3 or set `CX_GUI_FETCH_SDL=ON` |
| SDL3 reports missing X11 or Wayland on Linux | Install the [development packages](https://wiki.libsdl.org/SDL3/README-linux) |
| `cannot open output file` | Close the running program and build again |
| `static_assert` message from a widget function | An argument has the wrong type. The message names the expected arguments. |

### Problems while running

| Problem | Solution |
|---|---|
| The style does not appear | Print `ui.styleError()` and check that `assets` is next to the program |
| Text does not appear | Load a font file with `setFont` |
| Korean text in the source is broken | Save the source file as UTF-8 |
| A console window opens on Windows | Set the `WIN32_EXECUTABLE` property, as in [gui-template](https://github.com/cx-cpp/gui-template) |
| A file dialog returns an empty path on Linux at once | Install `xdg-desktop-portal` or `zenity` |
| A widget does not change after a variable changed | The variable was passed as a temporary value and copied. Pass the variable itself. |
| The program crashes after a list was changed | A list passed by reference was destroyed before the `Ui` |

When you report a problem, include the operating system, the compiler version, the CMake version and the full message.

## Limitations

| Area | Not supported |
|---|---|
| Text input | Password fields |
| Text | Several font families, italics, colors inside one label |
| Scroll | Horizontal scrolling, following new content automatically |
| Table | Horizontal scrolling, several selected rows, editing cells |
| List, table, tree | Typing a letter finds only `a`–`z` and `0`–`9` |
| Spin | Holding a button down does not repeat |
| Toggle | The thumb moves without animation |
| Tabs | Tabs on the side or the bottom, closing and moving tabs |
| Menus | Moving with arrow keys inside a menu, Tab to the menu bar |
| Widgets | Vertical sliders, color and date pickers |
| Images | Formats other than PNG and JPEG, photo rotation data, animation |
| Icons | Text, pictures and several colors inside an SVG icon. Gradients are drawn as plain shapes. |
| CSS | See [Unsupported CSS](style.md#unsupported-css) |
| Accessibility | Screen readers |
