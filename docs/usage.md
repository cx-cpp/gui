[English](usage.md) | [한국어](usage.ko.md)

[README](../README.md)

# Usage

## Fonts

- The library does not include a font.
- Load a font with `ui.fonts.addFontFromFile(path)`.
- For Korean text, use a font that has Hangul glyphs.
- The demo and the screenshot tool search for system fonts.
- Set `CX_GUI_FONT=/path/to/font.ttf` to choose a font.

## Window

```cpp
ui.begin("Log", {.width = 320, .max_height = 200});
ui.begin("Panel", {.resizable = false});
```

- `max_height`: the window grows with its content up to this height and scrolls beyond it. Without it, the height follows the content.
- `resizable = false`: disables resizing.
- Drag the bottom-right corner, the right edge or the bottom edge to resize a window.
- A direction the user has resized keeps its size. The other direction stays automatic.
- The minimum width is `min_width` (160 px by default). The minimum height is the title bar plus 40 px.
- Scroll with the mouse wheel, by dragging the scrollbar, or by clicking the scrollbar track.
- Widgets outside the visible area are not drawn and cannot be clicked.
- `ui.cursor()` returns the cursor for the current frame: `Arrow`, `IBeam`, `ResizeEW`, `ResizeNS` or `ResizeNWSE`. The SDL backends apply it.
- `ui.windowInfo(title, info)` fills a `WindowInfo` with the position, size and scroll offsets of a window. Use it to save and restore the layout.
- Style rules: `scrollbar` (`background` is the track, `accent` is the thumb, `size` is the width, `padding` is the margin) and `grip` (`mark` is the dot color, `size` is the grab area).

## Child regions and list boxes

```cpp
ui.beginChild("log", {0, 120});
for (auto& line : lines) ui.selectable(line.c_str(), false);
ui.endChild();

int sel = -1;
if (ui.listBox("files", sel, names, {.height = 126})) open(names[sel]);
```

- `beginChild(id, size)` creates a scrollable region inside a window. If `size.x` is 0 or less, the region fills the row.
- Any widget can go inside a child region, and regions can be nested.
- Scrollbars appear when the content is larger than the region. This applies to windows, child regions and multi-line inputs.
- One wheel step scrolls 48 px. Use `Shift` and the wheel, or a horizontal wheel (`io.mouse_wheel_x`), to scroll sideways.
- In a region that cannot scroll vertically, the plain wheel scrolls sideways.
- Wheel input goes to the innermost region under the mouse that can still scroll in that direction. At the end of its range, the input passes to the enclosing region.
- `listBox` returns `true` when the selection changes. A clicked list box takes focus, and `Up`, `Down`, `Home` and `End` move the selection.
- The selected item is scrolled into view.
- Style rules: `child`, `list`, `item` and `scrollbar`. The selected row is `item:checked`.

## Text input

```cpp
ui.inputText("Name", name);
ui.inputMultiline("##notes", text, {.width = -1, .height = 80});
ui.inputMultiline("##code", text, {.width = -1, .height = 150, .wrap = false});
```

- `inputText` is a single-line input.
- `inputMultiline` is a multi-line input. Long lines wrap at word boundaries.
- `.wrap = false` turns wrapping off, and the input scrolls sideways. Use it for code.

Editing:

- Selection: drag with the mouse, double-click for a word, triple-click for a paragraph (all text in a single-line input), `Shift`+click, `Shift`+arrow keys.
- Clipboard: `Ctrl+A`, `Ctrl+C`, `Ctrl+X`, `Ctrl+V`. Pasting into a single-line input replaces newlines and tabs with spaces.
- Undo and redo: `Ctrl+Z` to undo, `Ctrl+Shift+Z` or `Ctrl+Y` to redo.
- Consecutive typing, or consecutive Backspace and Delete, is one undo step. A pause longer than 1.5 s or a caret move starts a new step.
- Undo restores the selection. The history keeps 200 steps and is discarded when the application changes the text itself.
- Word wrap: lines break at word boundaries. A word wider than the field breaks between characters.
- `End` on a wrapped line moves to the end of that line. Copied text contains no newline characters added by wrapping.
- Word movement: `Ctrl+Left` and `Ctrl+Right`. Word deletion: `Ctrl+Backspace` and `Ctrl+Delete`.
- Multi-line: `Up` and `Down` keep the horizontal position. `Home` and `End` act on the displayed line, `Ctrl+Home` and `Ctrl+End` on the whole text.
- IME: the text being composed is drawn underlined at the caret. While composing, editing keys are left to the IME.
- The `selection` property of the `input` rule sets the selection color.

A custom platform backend must do the following. The SDL3 and SDL2 backends already do it.

- Fill `io.shift` and `io.ctrl` (Cmd on macOS), and forward `Ctrl+A/C/V/X/Z/Y` and the arrow keys with `io.addKey`.
- Keep the Shift and Ctrl state of a key event until the frame that handles it. Otherwise a quick `Ctrl+Z` is lost.
- Forward the composing text with `io.setComposition(text, cursor)` and the committed text with `io.addUtf8`. Clear the composition when the text is committed.
- Start the platform text input (IME) only while `ui.wantTextInput()` is `true`. Place the candidate window at `ui.imeRect()`.
- Connect the clipboard to `io.clipboard_get` and `io.clipboard_set`. Without them, copy and paste works only inside the library.

## Styles

Style rules define how widgets look. A rule can be written as CSS-like text or set from C++. Both change the same rules.

- `theme::dark()` and `theme::light()` are built-in themes written in CSS.
- Without a theme, widgets have no background or border.
- You can use a built-in theme and change only what you need from C++.

### 1. CSS

```css
:root { --accent: #ff5fa2; }
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26; border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }
```

- `:root { --accent: ... }` defines a variable. Changing it recolors everything that uses it.
- `button { radius: 12; padding: 18 8; }` rounds every button and sets its padding.
- A `background` with two colors is a top-to-bottom gradient.
- `button.neon` applies to buttons with the class `neon`.
- `button.neon:hover` applies in the `hover` state. The states are `hover`, `active`, `focus`, `disabled` and `checked`.

Load CSS from C++:

```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");
ui.style.reloadIfChanged();
```

- `addCss(text)` adds the rules in a string. Rules added later override earlier ones.
- `addFile(path)` adds the rules in a file.
- `reloadIfChanged()` reloads the files that changed. Call it every frame to see saved changes without restarting.

Properties:

| Property | Meaning |
|---|---|
| `background` | One color, or two colors for a top-to-bottom gradient |
| `border` | `width color`, for example `1 #444`. `border-width` and `border-color` also work |
| `radius` | Corner radius |
| `shadow` | `x y blur spread color`. A blur of 0 with a spread works as a focus ring |
| `color` | Text color |
| `accent` | Fill color of sliders and the caret |
| `mark` | Color of check marks and arrows |
| `selection` | Text selection color |
| `padding` | `horizontal vertical` |
| `font-size`, `height`, `size`, `spacing` | Font size, height, checkbox size, spacing |
| `transition` | Duration of the state-change animation, for example `0.14` or `200ms` |

- Colors: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(color, 0.5)`, `transparent` and `var(--name)`.
- Widgets: `window`, `title`, `label`, `button`, `checkbox`, `slider`, `input`, `progress`, `separator`, `header`, `scrollbar`, `grip`, `child`, `list` and `item`.
- `ui.style.errors()` lists the errors found while parsing.

### 2. C++

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(top, bottom);
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
ui.button("Delete", {.cls = "danger"});
```

- `rule("button:hover").background = ...` sets one property of a rule. The selector is the same as in CSS.
- `setGradient(top, bottom)` sets a top-to-bottom gradient.
- `setAccent(color)` sets the accent color of the theme.
- `setVariable("--radius", "12")` sets a CSS variable.
- `{.cls = "danger"}` gives one widget a class. In CSS, this is `button.danger`.
- The properties, colors and widgets are the same as in CSS.

## OpenGL backend

`cx::gui::gl::Renderer` draws with OpenGL 3.3 core or OpenGL ES 3.0. It does not link against OpenGL. You pass a function loader to `init`.

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* n) { return (void*)SDL_GL_GetProcAddress(n); });
gl.render(ui.render(), ui.fonts, framebuffer_width, framebuffer_height);
```

- `init(loader)`: call it once while a GL context is current. For ES, pass `{.glsl_version = "#version 300 es"}` as the second argument.
- `render(draw_data, fonts, width, height)`: draws into the bound framebuffer. Pass the framebuffer size in pixels. The GL state that the renderer changes is restored, so you can call it inside an engine frame.
- For an SDL window, create the backend without a renderer: `sdl3::Backend backend(win)`. Pass the result of `backend.finishFrame(ui)` to `gl.render()`. See `examples/sdl_demo.cpp`.

## Using the core without a backend

- The output of the core is `DrawData`, a list of triangles, and the font atlas in `ui.fonts`.
- To embed gui in a game engine, draw them with the engine's renderer and fill in `ui.io` every frame.
- `ui.wantCaptureMouse()` reports whether the UI is using the mouse.

## Limitations

- The IME candidate window is not drawn by the UI. The OS window is used.
- Word wrap is recalculated every frame. Very long text can be slow.
- Right-to-left text is not supported.
- Combo boxes, tabs, trees and tables are not available.
- Accessibility is not supported.
- Text is not scaled for HiDPI displays, so it looks soft.
- Only OpenGL is available as a GPU renderer. Vulkan, Direct3D and Metal are not supported.
- The font atlas has a fixed size of 1024 x 1024.
- There is no built-in default font.
- There is no C API.
