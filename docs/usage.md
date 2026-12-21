[English](usage.md) | [한국어](usage.ko.md)

[README](../README.md) / Usage

# Usage

How to build a UI with gui and how to connect gui to a window system or a renderer.

## Contents

- [Windows and scrolling](#windows-and-scrolling)
  - [Window](#window)
  - [Resizing](#resizing)
  - [Window info](#window-info)
  - [Child regions](#child-regions)
  - [List boxes](#list-boxes)
  - [Scrolling](#scrolling)
- [Fonts and text input](#fonts-and-text-input)
  - [Fonts](#fonts)
  - [Text input](#text-input)
  - [Keyboard and mouse](#keyboard-and-mouse)
  - [Undo and redo](#undo-and-redo)
  - [IME composition](#ime-composition)
- [Styles](#styles)
  - [1. CSS](#1-css)
  - [2. C++](#2-c)
- [SDL backend](#sdl-backend)
  - [OS window](#os-window)
  - [Renderer](#renderer)
  - [Frame order](#frame-order)
  - [Functions](#functions)
  - [Drawing with another renderer](#drawing-with-another-renderer)
- [OpenGL backend](#opengl-backend)
  - [Example](#example)
  - [Reference](#reference)
- [Custom backends](#custom-backends)
  - [Draw data](#draw-data)
  - [Input and IME](#input-and-ime)
  - [Core and backend](#core-and-backend)

## Windows and scrolling

Windows, child regions, list boxes and scrolling.

### Window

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

### Child regions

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

### List boxes

```cpp
std::vector<std::string> names = {"a.txt", "b.txt", "c.txt"};
int selected = -1;
if (ui.listBox("files", selected, names, {.height = 126})) std::printf("%s\n", names[selected].c_str());
```

`listBox` returns `true` when the selection changes.

- Click a list box to focus it. Then `Up`, `Down`, `Home` and `End` move the selection.
- The selected item scrolls into view.
- Without `height`, the list shows six rows.

### Scrolling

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
- The look of the scrollbar and the resize grip is set with the `scrollbar` and `grip` rules. See [Styles](#properties).

## Fonts and text input

Loading fonts, single-line and multi-line text input, keyboard shortcuts and undo.

### Fonts

```cpp
cx::gui::Context ui;
ui.fonts.addFontFromFile("DejaVuSans.ttf");
ui.fonts.addFontFromFile("NanumGothic.ttf");
```

The library does not include a font.
`addFontFromFile(path)` loads a `.ttf` or `.otf` file, and `addFontFromMemory(data, size)` loads a font from memory.
Both return `false` if the font cannot be loaded.

- Load at least one font before the first frame. `ui.fonts.hasFonts()` reports whether a font is loaded.
- Fonts form a fallback chain. The first font that contains a glyph is used for it.
- Add a font that has Hangul glyphs to display Korean text.
- Glyphs are rasterized when they are first used, so any size and any code point that the fonts contain can be displayed.

### Text input

```cpp
std::string name;
std::string notes;
std::string code;

ui.inputText("Name", name);
ui.inputMultiline("##notes", notes, {.width = -1, .height = 80});
ui.inputMultiline("##code", code, {.width = -1, .height = 150, .wrap = false});
```

| Widget | Description |
|---|---|
| `inputText` | Single-line input |
| `inputMultiline` | Multi-line input. Long lines wrap at word boundaries |

Both return `true` when the text changes.

- `.wrap = false` turns wrapping off in `inputMultiline`. The input scrolls sideways instead, which suits code.
- A word that is wider than the field breaks between characters.
- The text after `##` in a label is not displayed. It only tells apart widgets that have the same label, as in `"##notes"`.
- The selection color is the `selection` property. See [Styles](#properties).

### Keyboard and mouse

| Action | Keys |
|---|---|
| Select a word | Double-click |
| Select a paragraph | Triple-click. In a single-line input, this selects all text |
| Extend the selection | `Shift`+click, `Shift`+arrow keys |
| Select all, copy, cut, paste | `Ctrl+A`, `Ctrl+C`, `Ctrl+X`, `Ctrl+V` |
| Undo, redo | `Ctrl+Z`, `Ctrl+Shift+Z` or `Ctrl+Y` |
| Move by word | `Ctrl+Left`, `Ctrl+Right` |
| Delete by word | `Ctrl+Backspace`, `Ctrl+Delete` |
| Start or end of the line | `Home`, `End` |
| Start or end of the text | `Ctrl+Home`, `Ctrl+End` |

- On macOS, `Cmd` takes the place of `Ctrl`.
- Pasting into a single-line input replaces newlines and tabs with spaces.
- In a multi-line input, `Up` and `Down` keep the horizontal position.
- On a wrapped line, `Home` and `End` act on the displayed line.
- Copied text contains no newlines that wrapping added.

### Undo and redo

- Consecutive typing, or consecutive Backspace and Delete, is one undo step.
- A pause longer than 1.5 s or a caret move starts a new step.
- Undo restores the selection.
- The history keeps 200 steps.
- The history is discarded when the application changes the text itself.

### IME composition

The text that the IME is composing is drawn underlined at the caret.
While composing, the IME handles the editing keys.

The backend must start the platform text input and forward the composing text.
See [Custom backends](#input-and-ime).

## Styles

Style rules define how widgets look.

Style rules are written as CSS-like text or set from C++.
Both change the same rules.

- `cx::gui::theme::dark()` and `cx::gui::theme::light()` are built-in themes. They are strings of CSS.
- Without a theme, widgets have no background or border.
- The built-in themes define the classes `primary` and `danger` for buttons.
- A built-in theme and a few C++ calls are enough. Writing CSS is optional.

### 1. CSS

#### Rules

```css
:root { --accent: #ff5fa2; }
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26; border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }
```

| Rule | Description |
|---|---|
| `:root { --accent: ... }` | Defines a variable. Changing it recolors everything that uses it |
| `button { ... }` | Applies to every button |
| `button.neon { ... }` | Applies to buttons with the class `neon` |
| `button.neon:hover { ... }` | Applies in a state. The states are `hover`, `active`, `focus`, `disabled` and `checked` |

`background` with two colors is a top-to-bottom gradient.

To give a widget a class, pass `.cls`:

```cpp
ui.button("Delete", {.cls = "danger"});
```

#### Files and reloading

```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");
ui.style.reloadIfChanged();
```

| Function | Description |
|---|---|
| `addCss(text)` | Adds the rules in a string |
| `addFile(path)` | Adds the rules in a file |
| `reloadIfChanged()` | Reloads the files that changed.<br>Call it every frame to see saved changes without restarting |
| `errors()` | Lists the errors found while parsing |

Rules that are added later override earlier ones.

#### Properties

| Property | Description |
|---|---|
| `background` | One color, or two colors for a gradient |
| `border` | `width color`, for example `1 #444` |
| `radius` | Corner radius |
| `shadow` | `x y blur spread color` |
| `color` | Text color |
| `accent` | Fill color of sliders and the caret |
| `mark` | Color of check marks, arrows and the dots of `grip` |
| `selection` | Text selection color |
| `padding` | `horizontal vertical` |
| `font-size`, `height`, `size`, `spacing` | Font size, height, checkbox size and spacing |
| `transition` | Duration of the state-change animation, for example `0.14` or `200ms` |

The `scrollbar` rule uses `background` for the track, `accent` for the thumb and `size` for the width.
The `grip` rule is the resize handle of a window.
Its `size` is the size of the grab area.

#### Colors and widgets

- Colors: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(color, 0.5)`, `transparent` and `var(--name)`.
- Widget names: `window`, `title`, `label`, `button`, `checkbox`, `slider`, `input`, `progress`, `separator`, `header`, `scrollbar`, `grip`, `child`, `list` and `item`.

### 2. C++

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(cx::gui::Color::hex(0x4a90e2), cx::gui::Color::hex(0x2c5f9e));
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
```

| Function | Description |
|---|---|
| `rule(selector)` | Returns the rule for a CSS selector. Set its properties directly |
| `setGradient(top, bottom)` | Sets a top-to-bottom gradient |
| `setAccent(color)` | Sets the accent color of the theme |
| `setVariable(name, value)` | Sets a CSS variable |

## SDL backend

Window, input, IME, clipboard and cursor through SDL3 or SDL2.

`cx::gui::sdl::Backend` and `cx::gui::sdl2::Backend` have the same functions.
Switching between SDL3 and SDL2 changes the include and the namespace.

| | SDL3 | SDL2 |
|---|---|---|
| Header | `<cx/gui/backend/sdl3.h>` | `<cx/gui/backend/sdl2.h>` |
| Namespace | `cx::gui::sdl` | `cx::gui::sdl2` |
| CMake target | `cx::gui_sdl3` | `cx::gui_sdl2` |

The backend does the following:

- Converts SDL events to `ui.io`: mouse, wheel, text, keys and the Shift and Ctrl state.
- Treats `Cmd` as `Ctrl` on macOS.
- Connects the clipboard to the SDL clipboard.
- Applies the cursor shape of `ui.cursor()`.
- Starts and stops the SDL text input while a text field has focus, and places the IME candidate window at the caret.
- Draws `DrawData` with `SDL_Renderer`.

### OS window

```cpp
cx::gui::Window window("tool", 1280, 720, {.borderless = true, .maximized = true});
if (!window.ok()) return 1;
```

`cx::gui::Window` (`<cx/gui/window.h>`) creates the OS window.
It is part of `cx::gui_sdl3`, so it needs SDL3. The SDL2 backend does not have it.
The constructor takes the title and the size in pixels, and the options as an optional last argument.
Write only the options that differ from the default.

| Option | Default | Description |
|---|---|---|
| `resizable` | `true` | `false` disables resizing |
| `high_dpi` | `true` | Uses the real pixel size on HiDPI screens |
| `fullscreen` | `false` | Fills the whole screen |
| `borderless` | `false` | No title bar and no border |
| `maximized` | `false` | Starts maximized |
| `always_on_top` | `false` | Stays above other windows |
| `transparent` | `false` | Window with a transparent buffer |

| Function | Description |
|---|---|
| `ok()` | `false` if SDL or the window could not be started |
| `error()` | The message of SDL for a failure |
| `setPosition(x, y)` | Moves the window |
| `setMinSize(width, height)` | Sets the smallest size the user can resize to |
| `handle()` | The `SDL_Window*` as `void*` |

- The constructor starts SDL's video subsystem, and the destructor closes the window and stops it.
- `sdl::sdlWindow(window)` returns the `SDL_Window*` for SDL calls such as `SDL_CreateRenderer`.
- `sdl::Backend` accepts a `Window` directly.
- Destroy the `SDL_Renderer` and the `Backend` before the `Window`.

### Renderer

```cpp
cx::gui::sdl::Renderer renderer(window);
if (!renderer.ok()) return 1;
```

`cx::gui::sdl::Renderer` (`<cx/gui/renderer.h>`) creates the renderer that `sdl::Backend` draws with.
It belongs to a `Window` and is part of `cx::gui_sdl3`.
The constructor takes the window and, as an optional second argument, the name of an SDL render driver such as `"software"`.
Without a name, SDL chooses the driver.

| Function | Description |
|---|---|
| `ok()` | `false` if the window is not valid or the renderer could not be created |
| `error()` | The message for a failure |
| `handle()` | The `SDL_Renderer*` as `void*` |
| `fill(r, g, b, a)` | Fills the whole frame with a colour. Each value is 0 to 255, and `a` = 255 is opaque |
| `show()` | Shows the finished frame in the window |

- `sdl::sdlRenderer(renderer)` returns the `SDL_Renderer*` for SDL calls. `sdl::Backend` accepts a `Renderer` directly.
- The destructor destroys the renderer. Destroy the `Backend` before the renderer, and the renderer before the `Window`.

### Frame order

A frame calls the functions in this order:

1. `pollEvents(ui)` takes the input events. If you poll the events yourself, call `processEvent(ui, e)` for every SDL event instead.
2. `sync(ui)` reads the display size, the Shift and Ctrl state, the clipboard and the frame time.
3. `ui.newFrame()` starts the frame.
4. The widget calls.
5. `renderer.fill(r, g, b, a)` fills the frame with the background colour.
6. `backend.draw(ui)` draws the UI.
7. `renderer.show()` shows the finished frame in the window.

Call `fill` before `draw` in every frame. The contents of the frame buffer are undefined after `show`.

The complete loop is in the example of the [README](../README.md#example).

### Functions

| Function | Description |
|---|---|
| `Backend(window, renderer = nullptr)` | Creates the backend. `window` is a `cx::gui::Window` or an `SDL_Window*`.<br>`renderer` is a `cx::gui::sdl::Renderer` or an `SDL_Renderer*`. Pass one to draw with `draw` |
| `pollEvents(ui)` | Takes every pending SDL event and handles it like `processEvent`.<br>Returns an `Events` object. `close()` is `true` once the user asks to close the window |
| `processEvent(ui, e)` | Handles one SDL event.<br>Returns `true` if the UI wants the event: the mouse is over a window, a widget is being dragged, or a text field has focus.<br>The application can skip its own handling then |
| `sync(ui)` | Sets the display size and the frame time. Sets the Shift and Ctrl state and connects the clipboard.<br>Call it right before `ui.newFrame()` |
| `draw(ui)` | Calls `finishFrame`, then draws the UI on top of the renderer content.<br>Without an `SDL_Renderer`, it draws nothing |
| `finishFrame(ui)` | Ends the frame without drawing.<br>Returns the `DrawData`, applies the cursor and updates the text input state |
| `framebufferSize(w, h)` | Size of the drawable area in pixels. It differs from the window size on HiDPI screens |

- A quick `Ctrl+Z` that is released before the next frame still counts. The backend keeps the Shift and Ctrl state of a key event until that frame.
- The SDL2 backend needs SDL 2.0.18 or later because it draws with `SDL_RenderGeometryRaw`.

### Drawing with another renderer

Create the backend without a renderer and draw the data from `finishFrame` yourself.
The following lines draw with OpenGL.
See [OpenGL backend](#opengl-backend) for the setup of `gl`.

```cpp
cx::gui::sdl::Backend backend(win);
const cx::gui::DrawData& data = backend.finishFrame(ui);
int w, h;
backend.framebufferSize(w, h);
gl.render(data, ui.fonts, w, h);
```

## OpenGL backend

Drawing `DrawData` with OpenGL 3.3 core or OpenGL ES 3.0.

`cx::gui::gl::Renderer` (`<cx/gui/backend/opengl.h>`, CMake target `cx::gui_gl`) draws the `DrawData` of the core.

- The header needs no OpenGL header, and the target does not link against an OpenGL library.
- The application passes a function loader to `init`.
- The renderer draws into the bound framebuffer and restores the OpenGL state that it changes.
  It can be called in the middle of an existing frame of an engine.

### Example

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* name) { return (void*)SDL_GL_GetProcAddress(name); });
gl.render(ui.render(), ui.fonts, framebuffer_width, framebuffer_height);
```

For an SDL window, use the backend without a renderer.
See [Drawing with another renderer](#drawing-with-another-renderer).

### Reference

| Function | Description |
|---|---|
| `init(get_proc, options)` | Creates the shader and the buffers. A GL context must be current.<br>Returns `false` if a function is missing or a shader fails. `error()` has the reason |
| `render(data, atlas, fb_width, fb_height)` | Draws into the bound framebuffer. Pass the framebuffer size in pixels |
| `shutdown()` | Frees the GL objects. The context must still be current.<br>The destructor calls it, so call it yourself if the context may be gone by then |
| `ready()` | `true` after a successful `init` |

| Option | Default | Description |
|---|---|---|
| `glsl_version` | `"#version 330 core"` | Shader header. For OpenGL ES, use `"#version 300 es"` |
| `linear_filter` | `false` | Linear sampling of the font atlas.<br>Nearest sampling keeps text crisp at 1x and matches the software renderer. Linear sampling is smoother when the framebuffer is larger than the UI |

- The UI works in window coordinates. `render` maps `data.display_size` onto the whole framebuffer, so HiDPI needs no extra scaling.
- `get_proc` can be `SDL_GL_GetProcAddress`, `glfwGetProcAddress`, `eglGetProcAddress` or any function of the type `void* (*)(const char*)`.
- The output matches the software renderer.

## Custom backends

The data that a backend receives and the input that it must provide.

A backend has two jobs:

- Fill `ui.io` every frame before `ui.newFrame()`.
- Draw the `DrawData` that `ui.render()` returns, with the font atlas in `ui.fonts`.

The core has no window or graphics API dependency.
The backends in this repository are the reference: [SDL backend](#sdl-backend) and [OpenGL backend](#opengl-backend).

### Draw data

`ui.render()` returns a `DrawData`. The data is valid until the next call of `render()`.
It is a list of triangles with a color per vertex and one shared texture.

| Member | Description |
|---|---|
| `vtx` | `DrawVert`: `pos` (`Vec2`), `uv` (`Vec2`) and `col` (RGBA8, red in the lowest byte) |
| `idx` | 32-bit indices into `vtx` |
| `cmds` | `DrawCmd`: `clip` (a `Rect`), `idx_offset` and `idx_count`. Draw each range of indices with its clip rectangle |
| `display_size` | Size of the UI in window coordinates |

The texture is the font atlas of `ui.fonts`.

| Function | Description |
|---|---|
| `pixels()` | A8 pixels, `width() * height()` bytes |
| `width()`, `height()` | Size of the texture |
| `version()` | Increases whenever the pixels change. Upload the texture again when it changes |
| `whiteUV()` | UV of a solid white texel. Untextured geometry uses it |

Draw with alpha blending that uses the source alpha and one minus the source alpha for the color.
The texel supplies the alpha of text, and the vertex color supplies the color.

`cx::gui::software::render(data, atlas, image, clear)` in `<cx/gui/backend/software.h>` is a CPU implementation of this.
A GPU backend has to reproduce its output.

### Input and IME

Set these members of `ui.io` every frame.

| Member | Description |
|---|---|
| `display_size` | Window size in window coordinates |
| `dt` | Frame time in seconds |
| `mouse_pos` | Mouse position |
| `mouse_down[3]` | Left, right and middle button |
| `mouse_wheel`, `mouse_wheel_x` | Wheel movement of the frame. A positive vertical value means scrolling up |
| `shift`, `ctrl` | Modifier keys. `ctrl` is `Cmd` on macOS |
| `clipboard_get`, `clipboard_set` | Clipboard functions. Without them, copy and paste works only inside the library |

Send keyboard input with these functions.

| Function | Description |
|---|---|
| `addUtf8(text)`, `addChar(cp)` | Committed text |
| `addKey(key)` | A key press. Key repeat counts as a press |
| `setComposition(text, cursor)` | Text that the IME is composing, and the caret position in characters |

- The keys are `Backspace`, `Delete`, `Left`, `Right`, `Up`, `Down`, `Home`, `End`, `Enter`, `Escape` and `Tab`.
- `A`, `C`, `V`, `X`, `Z` and `Y` are sent only while `ctrl` is down.
- Keep the Shift and Ctrl state of a key event until the frame that handles it. Otherwise a quick `Ctrl+Z` is lost.
- When text is committed, clear the composition: `io.composition.clear()`.
- Start the platform text input only while `ui.wantTextInput()` is `true`, and place the candidate window at `ui.imeRect()`.
- `ui.wantCaptureMouse()` and `ui.wantCaptureKeyboard()` tell whether the UI uses the input. If they are `true`, do not pass the input to the application.

### Core and backend

| Task | Core | Backend |
|---|---|---|
| Wheel | Decides the direction. For example, `Shift` and the wheel scroll sideways | Forwards the wheel values |
| Cursor shape | Chooses it with `ui.cursor()` | Applies it to the window |
| IME composition | Draws the composing text in the text field | Receives it from the platform and sends it with `setComposition` |
| Text input state and candidate window | Reports `wantTextInput()` and `imeRect()` | Starts and stops the text input and places the window |
| Clipboard | Calls `clipboard_get` and `clipboard_set` | Connects them to the system clipboard |
| Undo and redo | Keeps the history | Sends `Ctrl+Z` and `Ctrl+Y` as keys |
