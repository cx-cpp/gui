# gui

A C++20 GUI library (prototype) that needs no runtime. Like Dear ImGui, a few lines of code produce a UI, and
**the design of every widget can be changed with CSS-like rules or through a C++ API.**

```cpp
ui.newFrame();
ui.begin("Settings");
if (ui.button("Save", {.cls = "primary"})) save();
ui.checkbox("Anti-aliasing", aa);
ui.slider("Volume", volume, 0.f, 1.f);
ui.inputText("Name", name);
ui.end();
const cx::gui::DrawData& d = ui.render();   // a list of triangles; any renderer can draw it
```

| Dark | Light |
|---|---|
| ![dark](docs/01_dark.png) | ![light](docs/04_light.png) |
| Text selection, list box, multi-line input | Word wrap and undo |
| ![editor](docs/09_editor_select_all.png) | ![wrap](docs/12_notes_wrap_undo.png) |

## Building

```
cmake -S . -B build -G Ninja
cmake --build build
./build/cx_gui_test_core        # core tests (283 checks)
./build/cx_gui_test_gl          # OpenGL backend tests (26 checks): creates headless GL 3.3 core and ES 3.0 contexts via EGL
                                # and compares the output with the CPU rasteriser pixel by pixel
./build/cx_gui_screenshot out   # writes PNG screenshots without a window
./build/cx_gui_demo             # window demo (SDL3, or SDL2 if SDL3 is not found); saving examples/theme_custom.css reloads the styles live
./build/cx_gui_demo_sdl2        # the same demo on SDL2 (built only when both SDL3 and SDL2 are found)
./build/cx_gui_demo --gl        # the same demo drawn by the OpenGL backend
SDL_VIDEODRIVER=dummy ./build/cx_gui_demo --script out/x.bmp            # verifies the event path on a machine without a display
SDL_VIDEODRIVER=offscreen ./build/cx_gui_demo --gl --script out/x.bmp   # the same check through the GL path (needs Mesa software GL or similar)
```

### Windows

Needs Visual Studio 2022 (the "Desktop development with C++" workload), CMake 3.21+ and SDL3 (or SDL2) for the window demo.
The core, the CPU rasteriser, the tests and `cx_gui_screenshot` need nothing else.

```
:: SDL3 through vcpkg (use sdl2:x64-windows for SDL2)
vcpkg install sdl3:x64-windows
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
build\Release\cx_gui_demo.exe            :: SDL_Renderer path
build\Release\cx_gui_demo.exe --gl       :: OpenGL path
ctest --test-dir build -C Release         :: core tests (the EGL based GL test is skipped on Windows)
```

With the official SDL development zip (VC) pass `-DSDL3_DIR=C:/SDL3-3.x.y/cmake` (or `-DSDL2_DIR=C:/SDL2-2.x.y/cmake`) instead of
the toolchain file. `SDL3.dll` (or `SDL2.dll`) is copied next to the demo executable by the build; the cx::gui libraries
are static, so it is the only DLL the demo needs besides the Visual C++ runtime. The demo looks for Segoe UI and Malgun Gothic in
`C:/Windows/Fonts`; set `CX_GUI_FONT` to a font file to use another one. Sources are UTF-8, so the build passes `/utf-8`
to MSVC. Only 64-bit Windows has been considered: the OpenGL function pointers are declared without `APIENTRY`.

## Quick start: a new project

Start from an empty folder that will hold your own program:

```
hello_gui/
  CMakeLists.txt
  main.cpp
  external/gui/        <- the library (step 1, option A or B)
```

### 1. Get the library (pick one)

**A. Clone it into your project.** The library has no dependencies besides an optional SDL.

```
cd hello_gui
git clone https://github.com/cx-cpp/gui external/gui
```

**B. Add it as a git submodule** (your repository then records which version you use).

```
cd hello_gui
git submodule add https://github.com/cx-cpp/gui external/gui
```

On a fresh clone of your own project, fetch the submodule with `git clone --recurse-submodules <url>`
(or `git submodule update --init` afterwards).

**C. Let CMake download it.** No clone and no `external/` folder; see the `CMakeLists.txt` below.

### 2. `CMakeLists.txt`

With option A or B:

```cmake
cmake_minimum_required(VERSION 3.21)
project(hello_gui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)               # your own code needs C++20 too (the library's headers use it)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/gui)           # defines cx::gui, cx::gui_sdl3, ...

add_executable(hello_gui main.cpp)
target_link_libraries(hello_gui PRIVATE cx::gui cx::gui_sdl3)
```

With option C, replace the `add_subdirectory` line with:

```cmake
include(FetchContent)
FetchContent_Declare(gui
  GIT_REPOSITORY https://github.com/cx-cpp/gui.git
  GIT_TAG main                           # pin a commit hash here for reproducible builds
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(gui)
```

Which targets to link (the full list is in the table below): `cx::gui` is always needed. Add `cx::gui_sdl3`
(or `cx::gui_sdl2`) for a window, input and IME, and `cx::gui_gl` if you draw with OpenGL. To only produce `DrawData`
for your own engine, link `cx::gui` alone.

On Windows also copy the SDL DLL next to your executable (the library does this for its own demo):

```cmake
if(WIN32)
  add_custom_command(TARGET hello_gui POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:hello_gui> $<TARGET_FILE_DIR:hello_gui>
    COMMAND_EXPAND_LISTS)
endif()
```

### 3. `main.cpp`

A window with one button, drawn through SDL_Renderer:

```cpp
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <cx/gui/backend/sdl3.h>
#include <cx/gui/gui.h>

int main(int argc, char** argv) {
    const char* font = argc > 1 ? argv[1] : std::getenv("CX_GUI_FONT");  // path to a .ttf / .otf file
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
    SDL_Window* win = SDL_CreateWindow("hello", 480, 300, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    SDL_Renderer* ren = SDL_CreateRenderer(win, nullptr);

    cx::gui::Context ui;
    if (!font || !ui.fonts.addFontFromFile(font)) {
        std::fprintf(stderr, "usage: hello_gui <font.ttf>   (or set CX_GUI_FONT)\n");
        return 1;
    }
    ui.style.addCss(cx::gui::theme::dark());
    cx::gui::sdl3::Backend backend(win, ren);

    int clicks = 0;
    for (bool running = true; running;) {
        for (SDL_Event e; SDL_PollEvent(&e);) {
            if (e.type == SDL_EVENT_QUIT) running = false;
            backend.processEvent(ui, e);
        }
        backend.newFrame(ui);
        ui.newFrame();
        if (ui.begin("Hello")) {
            if (ui.button("Click me")) ++clicks;
            ui.label("Clicked " + std::to_string(clicks) + " times");
            ui.end();
        }
        SDL_SetRenderDrawColor(ren, 11, 12, 15, 255);
        SDL_RenderClear(ren);
        backend.render(ui);
        SDL_RenderPresent(ren);
    }
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
```

### 4. Build and run

```
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/SDL3    # the prefix is only needed if SDL3 is not installed system-wide
cmake --build build
./build/hello_gui /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf    # any .ttf or .otf file
```

On Windows with SDL3 from vcpkg (`vcpkg install sdl3:x64-windows`), in a Visual Studio command prompt:

```
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
build\Release\hello_gui.exe C:\Windows\Fonts\malgun.ttf
```

### If it does not work

| Message | Cause and fix |
|---|---|
| `Target "hello_gui" links to: cx::gui_sdl3 ... but the target was not found` (CMake prints it on several lines) | SDL3 was not found, so the SDL3 backend was skipped. Look for `SDL3 not found: skipping cx_gui_sdl3` in the CMake output, then pass `-DCMAKE_PREFIX_PATH=<SDL3 install folder>` (or `-DSDL3_DIR=<folder with SDL3Config.cmake>`). To use SDL2 instead, link `cx::gui_sdl2` and include `<cx/gui/backend/sdl2.h>`. |
| `usage: hello_gui <font.ttf>` | The library ships no font. Pass a font file as the first argument or set `CX_GUI_FONT`. For Korean text use a font that has Hangul, e.g. `malgun.ttf` on Windows or NanumGothic on Linux. |
| Compile errors in the library headers, for example `defaulted 'operator==' ... only available with '-std=c++20'` | Your project is compiled below C++20. Set `CMAKE_CXX_STANDARD` to 20 or higher. |
| Korean string literals in your own source come out garbled with MSVC | Add `if(MSVC) add_compile_options(/utf-8) endif()` to your `CMakeLists.txt`; the library sets this only for its own files. |

## Using it in a project

```cmake
add_subdirectory(external/gui)                           # or fetch it with FetchContent
target_link_libraries(my_app PRIVATE cx::gui cx::gui_gl) # link only the backends you need
```
```cpp
#include <cx/gui/gui.h>
using namespace cx::gui;       // or spell it out: cx::gui::Context
```

In code the namespace is `cx::gui`. The `cx` prefix keeps the names from colliding with other libraries.

| CMake target | Contents | Header |
|---|---|---|
| `cx::gui` | Core: widgets, styling, layout, text. No platform or GPU dependencies | `<cx/gui/gui.h>` |
| `cx::gui_gl` | OpenGL 3.3 core / ES 3.0 renderer | `<cx/gui/backend/opengl.h>` |
| `cx::gui_sdl3` | SDL3 window, input, IME, clipboard (built only if SDL3 is found) | `<cx/gui/backend/sdl3.h>` |
| `cx::gui_sdl2` | The same for SDL2 (built only if SDL2 is found) | `<cx/gui/backend/sdl2.h>` |
| `cx::gui_software` | CPU rasteriser (tests, screenshots) | `<cx/gui/backend/software.h>` |

- When the library is added as a subdirectory of another project, the examples and tests are not built. They are enabled only for the top-level project; to turn them on explicitly, pass `-DCX_GUI_BUILD_EXAMPLES=ON -DCX_GUI_BUILD_TESTS=ON`.
- All macros and CMake options use the `CX_GUI_` prefix (`CX_GUI_BUILD_SDL3`, `CX_GUI_BUILD_SDL2`, `CX_GUI_FONT`, ...).

No font is bundled with the library. `examples/font_search.h` looks for a system font, and
`CX_GUI_FONT=/path/font.ttf` selects one explicitly. To display Korean, add a Korean font with `addFontFromFile`.

## Scrolling and window resizing

```cpp
ui.begin("Log", {.width = 320, .max_height = 200});   // scrolls beyond 200 px
ui.begin("Panel", {.resizable = false});               // disables resizing
```
- A window's height follows its content by default. With `max_height` it grows up to that height, and the content scrolls beyond it.
- A window can be resized by dragging the **bottom-right corner** (both directions), the **right edge** (width) or the **bottom edge** (height).
  A direction that was resized by the user stays fixed at that value; the other direction remains automatic. The minimum size is 160 px wide (`min_width`) and title bar + 40 px tall.
- Scrolling works with the mouse wheel (smooth), by dragging the scrollbar, or by clicking the scrollbar track (jumps to that position).
  Widgets scrolled out of view are neither drawn nor clickable.
- The mouse cursor shape is available from `ui.cursor()` (`Arrow, IBeam, ResizeEW, ResizeNS, ResizeNWSE`). The SDL backend applies it automatically.
- `ui.windowInfo("Title", info)` returns a window's position, size and scroll offsets (for saving and restoring layouts).
- Styles: `scrollbar` (`background` = track, `accent` = thumb, `size` = width, `padding` = margin), `grip` (`mark` = dot colour, `size` = grab area).

## Child regions, list boxes and horizontal scrolling

```cpp
ui.beginChild("log", {0, 120});            // width 0 = the full row, height 120; a scrollbar appears when the content overflows
for (auto& line : lines) ui.selectable(line.c_str(), false);
ui.endChild();                              // any widget can go inside, and regions can be nested

int sel = -1;
if (ui.listBox("files", sel, names, {.height = 126})) open(names[sel]);   // returns true when the selection changes
```
- **Horizontal scrolling** appears automatically in windows, child regions and multi-line inputs when the content is wider than the view.
  One wheel notch scrolls 48 px. Use `Shift+wheel` or a horizontal wheel (`io.mouse_wheel_x`) to scroll sideways; in a region that cannot scroll vertically, the plain wheel scrolls sideways too.
- Wheel input goes to the **innermost region under the mouse that can still move** in that direction. At its end, the input passes to the enclosing region (the window).
- A list box takes focus when clicked; after that `Up`, `Down`, `Home` and `End` move the selection, and the selected item is scrolled into view.
- Styles: `child`, `list`, `item` (`item:checked` is the selected row), `scrollbar`.

## Text input

```cpp
ui.inputText("Name", name);                        // single line
ui.inputMultiline("##notes", text, {.width = -1, .height = 80});                 // multi-line: long lines wrap at word boundaries
ui.inputMultiline("##code", text, {.width = -1, .height = 150, .wrap = false});  // for code: no wrapping, scrolls sideways
```
| Feature | Behaviour |
|---|---|
| Selection | Mouse drag; double-click selects a word; triple-click selects a paragraph (everything in a single-line input); `Shift+click`; `Shift+arrows` |
| Copy / paste | `Ctrl+A / C / X / V`. Pasting into a single-line input turns newlines and tabs into spaces |
| Undo / redo | `Ctrl+Z` to undo; `Ctrl+Shift+Z` or `Ctrl+Y` to redo. A run of typing, or a run of Backspace/Delete, forms one step (a pause longer than 1.5 s or a caret move ends the run), and undoing restores the selection. History is limited to 200 steps and is discarded if the application changes `value` itself |
| Word wrap | Lines break at word boundaries; a word wider than the field breaks between characters. `End` on a wrapped line stays at the end of that line, and copying never adds newline characters |
| Word-wise editing | `Ctrl+Left/Right`, `Ctrl+Backspace/Delete` |
| Multi-line | `Up`/`Down` remember the horizontal position (in pixels). `Home`/`End` act on the visual line, `Ctrl+Home`/`Ctrl+End` on the whole document |
| Hangul composition | The text being composed (preedit) is drawn underlined at the caret. While composing, editing keys are left to the IME |
| Style | The `selection` colour of `input` (`selection: alpha(var(--accent), 0.40)`) |

What a backend has to do (the SDL3 and SDL2 backends already do all of it):
- Fill `io.shift` and `io.ctrl` (Cmd on macOS), and forward `Ctrl+A/C/V/X/Z/Y` and the arrow keys with `io.addKey`. The Shift/Ctrl state at the time of a key event must still be visible in the frame that handles it: the SDL backend keeps the state from the event, so a `Ctrl+Z` that is pressed and released quickly is not lost.
- Forward the text being composed with `io.setComposition(text, cursor)` and committed text with `io.addUtf8`, and clear the composition when the text is committed.
- Start the platform's text input (IME) only while `ui.wantTextInput()` is true, and place the candidate window at `ui.imeRect()`.
- Connect the clipboard to `io.clipboard_get` / `io.clipboard_set`. Without it, copy and paste works only inside the library.

## OpenGL backend

`cx::gui::gl::Renderer` (`include/cx/gui/backend/opengl.h`) draws with OpenGL 3.3 core or OpenGL ES 3.0.
**It needs neither GL headers nor a GL library at link time**; you only pass a function loader, so it works with SDL, GLFW, EGL, a game engine, and so on.

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* n) { return (void*)SDL_GL_GetProcAddress(n); });   // a GL context must be current
// for ES: gl.init(loader, {.glsl_version = "#version 300 es"});

// every frame
ui.newFrame();  /* ...widgets... */
const cx::gui::DrawData& d = ui.render();
gl.render(d, ui.fonts, framebuffer_width, framebuffer_height);   // draws into the currently bound framebuffer
```
- **HiDPI**: the UI keeps working in window coordinates. Pass the framebuffer size in pixels and the output is scaled automatically. For smoother text on a scaled framebuffer, use `{.linear_filter = true}`.
- **Embedding in an engine**: every piece of GL state the renderer changes (program, VAO, buffers, texture unit, blending, scissor, viewport, depth/cull/stencil, colour mask, pixel-store state) is saved and restored, so it is safe to call in the middle of an engine frame.
- To use it with an SDL window, create the backend without a renderer, as in `sdl3::Backend backend(win)` (or `sdl2::Backend`; the interface is the same), and pass the `DrawData` returned by `backend.finishFrame(ui)` to `gl.render()` (see the `--gl` path in `examples/sdl_demo.cpp`).
- Colour is blended with straight alpha and the destination alpha is accumulated, so drawing into a transparent framebuffer composites correctly.

## Changing the design

There are three ways to do it, and all of them use the same rule system.

CSS is optional. Every widget gets its look from a rule system; CSS text is one way to write the rules, and the
built-in `theme::dark()` and `theme::light()` are written in it. You do not have to write any CSS yourself:
add a built-in theme and change what you want from C++ (way 2 below). Without any theme the widgets have no
backgrounds or borders and only the text and marks are drawn.

**1. A CSS file** (live reload, no recompilation)

```css
:root { --accent: #ff5fa2; }                       /* one variable recolours everything */
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26;         /* top-to-bottom gradient */
              border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }       /* states: hover active focus disabled checked */
```
```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");   // rules added later override earlier ones
ui.style.reloadIfChanged();         // call it every frame to pick up saved changes automatically
```

**2. C++ code**

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(top, bottom);
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
```

**3. A class per widget**: `ui.button("Delete", {.cls = "danger"})` corresponds to `button.danger` in CSS.

| Property | Meaning |
|---|---|
| `background` | One colour (solid) or two colours (top-to-bottom gradient) |
| `border` | `width colour` (for example `1 #444`); `border-width` and `border-color` also work |
| `radius` | Corner radius |
| `shadow` | `x y blur spread colour` (blur 0 with a spread can be used as a focus ring) |
| `color` / `accent` / `mark` / `selection` | Text colour / fill colour (slider, caret) / check mark and arrow colour / text selection colour |
| `padding` | `horizontal vertical` |
| `font-size`, `height`, `size`, `spacing` | Font size, height, checkbox size, spacing |
| `transition` | Duration of the state-change animation (`0.14`, `200ms`) |

Colours: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(colour, 0.5)`, `transparent`, `var(--name)`.
Widget names: `window title label button checkbox slider input progress separator header scrollbar grip child list item`

## Structure

```
include/cx/gui/*.h, src/               include/cx/gui/backend/*.h, backends/
 core (no platform/GPU dependency)     software  CPU rasteriser -> PNG (tests, screenshots, reference output)
 types, font (stb_truetype),           opengl    GL 3.3 core / ES 3.0 renderer (you pass a loader)
 draw (triangle list), style, context  sdl3/sdl2 window, input, IME, clipboard, cursors (+ drawing through SDL_Renderer)
```
The only output of the core is `DrawData`: vertex-coloured triangles and one atlas texture. To integrate the library into a game engine,
draw the `DrawData` with the engine's renderer and fill in `io`. `wantCaptureMouse()` tells whether the UI is using the mouse.

## Where to put debug code

| Symptom | Where to add it |
|---|---|
| Clicks or hover do not work | At the top of `Context::behavior()` in `src/context.cpp`, print `hovered_window_`, `r`, `io.mouse_pos` and `active_id_` |
| Scroll position or range is wrong (windows, child regions, inputs) | At the top of `Context::scrollEnd()` in `src/scroll.cpp`, print `view` and `content`, and right after the calculation print `s.max_x` and `s.max_y`. For a window's `content` values, print `content_h` and `content_w` right after they are computed in `Context::end()` (`src/context.cpp`) |
| The wheel scrolls the wrong region | In `Context::newFrame()` (`src/context.cpp`), just before the `if (can)` line of the loop that chooses `wheel_target_`, print `r.id`, `r.visible` and `can`. Regions are registered in `registerWheelRegion()` (`src/scroll.cpp`) |
| Scrollbar dragging does not work | At the `in.pressed` line of `Context::scrollBegin()` (`src/scroll.cpp`), print `s.hit_v`, `s.hit_h` and `io.mouse_pos` (the areas are the ones stored in the previous frame) |
| Rows in a child region or list cannot be clicked | At the top of `Context::behavior()`, print `r` together with `w.content_clip`. A row outside `content_clip` cannot be clicked (the 2 px gap between rows is not clickable either) |
| Text selection or caret position is off | In the `caretFromMouse` lambda in `src/textedit.cpp`, print `m.x - originX()` and the returned byte offset. For keyboard input, print `frame_keys_[]`, `io.ctrl` and `io.shift` at the top of the `// ---- keyboard` block |
| Wrapping is wrong, or the caret is drawn on the wrong line | At the end of `wrapLogical()` in `src/textedit.cpp` (just before `out.push_back`), print `pos`, `cut`, `cur` and `width`. For the line the caret is drawn on, print `caret`, `ws.eol_pos` and `k` in the `caretLineOf` lambda (the key point is whether `eol_pos` is cleared every time the caret moves) |
| Ctrl+Z does nothing | Just before the `if (ctrl) {` line in `textEdit()`, print `ctrl`, `shift`, `key(Key::Z)` and `ws.undo.size()`. If `ctrl` is 0, the backend did not fill in the Shift/Ctrl state; if `ws.undo.size()` is 0, `apply()` did not record the edit |
| Hangul composition is invisible or overlaps | In the backend, just before `io.setComposition()` is called (for SDL, the `SDL_EVENT_TEXT_EDITING` case in `backends/sdl3.cpp`, or `SDL_TEXTEDITING` in `backends/sdl2.cpp`), print `e.edit.text`. In the core, print `io.composition` at the `const bool composing` line of `textEdit()` |
| Resizing cannot be grabbed | Inside the `zones[]` loop of `Context::begin()`, print `z.r` and `in.hovered` (the zones are based on the window size of the previous frame) |
| The wrong window reacts when windows overlap | Right after the "topmost window under the mouse" loop in `Context::newFrame()`, print `hovered_window_` |
| Widget position or size is wrong | At the end of `Context::allocate()`, print `r`, `w.line_top` and `w.line_h` |
| A style has no effect | At the end of `StyleSheet::resolve()`, print `hits.size()` and `s.background`, and check `ui.style.errors()` |
| The rendering looks broken | Save a PNG with the software renderer and compare (`build/cx_gui_screenshot`). This tells immediately whether the GPU backend or the core is at fault. For GL, `./build/cx_gui_test_gl out` writes the CPU and GL images to `out/gl_parity_*.png` |
| Nothing is visible with GL | At the top of `Renderer::render()` in `backends/opengl.cpp`, print `m.ready`, `fb_w`, `fb_h`, `d.vtx.size()` and `d.display_size`; just before `glDrawElements`, print `glGetError()` and the scissor values (`x0, fb_h - y1, x1 - x0, y1 - y0`). If the first frame is visible but later ones are not, check the texture binding (`uploadAtlas`) |
| The GL shader does not compile | If `gl.init()` returns false, `gl.error()` holds the shader log. For ES, `glsl_version` must be `"#version 300 es"` |
| Text is missing or shown as boxes | In `FontAtlas::glyph()`, if `gi` (the glyph index) is 0, the font does not contain that character |

## Not supported yet (outside the prototype's scope)

- Drawing the IME candidate window in the UI (the OS window has to be used for now)
- Caching the word-wrap computation for very long texts (it is recomputed every frame)
- Bidirectional (RTL) text
- Combo boxes, tabs, trees, tables
- Accessibility
- HiDPI font scaling (text is currently scaled up and looks soft)
- Vulkan, D3D and Metal backends (only OpenGL is supported; connecting ImGui's backends through an adapter is an option)
- Growing the font atlas (fixed at 1024²)
- A built-in default font
- A C ABI
