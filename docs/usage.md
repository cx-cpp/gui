[English](usage.md) | [한국어](usage.ko.md)

[README](../README.md)

# Usage

## Fonts

The library does not include a font. Load one with `ui.fonts.addFontFromFile(path)`.

- Use a font that has Hangul glyphs to display Korean text.
- The demo and the screenshot tool search for system fonts. Set `CX_GUI_FONT=/path/to/font.ttf` to choose one.

## Windows

```cpp
ui.begin("Log", {.width = 320, .max_height = 200});
ui.begin("Panel", {.resizable = false});
```

- `max_height` limits the height. The content scrolls beyond it. Without it, the height follows the content.
- `resizable = false` disables resizing.
- Drag the bottom-right corner, the right edge or the bottom edge to resize a window. A direction resized by the user keeps its size, and the other direction stays automatic.
- The minimum width is `min_width` (160 px by default). The minimum height is the title bar plus 40 px.
- Scroll with the mouse wheel, by dragging the scrollbar, or by clicking the scrollbar track. Widgets outside the visible area are not drawn and cannot be clicked.
- `ui.cursor()` returns the cursor shape for the current frame. The SDL backends apply it.
- `ui.windowInfo(title, info)` returns the position, size and scroll offsets of a window. Use it to save and restore the layout.

## Child regions and list boxes

```cpp
ui.beginChild("log", {0, 120});
for (auto& line : lines) ui.selectable(line.c_str(), false);
ui.endChild();

int sel = -1;
if (ui.listBox("files", sel, names, {.height = 126})) open(names[sel]);
```

- `beginChild(id, size)` creates a scrollable region inside a window. A width of 0 or less fills the row.
- A child region can contain any widget, including other child regions.
- `listBox` returns `true` when the selection changes. Click a list box to focus it, then use `Up`, `Down`, `Home` and `End`.
- Windows, child regions and multi-line inputs show a horizontal scrollbar when the content is wider than the view.
- One wheel step scrolls 48 px. Use `Shift` and the wheel, or a horizontal wheel (`io.mouse_wheel_x`), to scroll sideways.
- The wheel scrolls the innermost region under the mouse that can still scroll in that direction. At the end of its range, the enclosing region scrolls.

## Text input

```cpp
ui.inputText("Name", name);
ui.inputMultiline("##notes", text, {.width = -1, .height = 80});
ui.inputMultiline("##code", text, {.width = -1, .height = 150, .wrap = false});
```

- `inputText` is a single-line input.
- `inputMultiline` is a multi-line input. Long lines wrap at word boundaries.
- `.wrap = false` turns wrapping off, and the input scrolls sideways. Use it for code.

| Action | Keys |
|---|---|
| Select a word | Double-click |
| Select a paragraph | Triple-click (all text in a single-line input) |
| Extend the selection | `Shift`+click, `Shift`+arrow keys |
| Select all, copy, cut, paste | `Ctrl+A`, `Ctrl+C`, `Ctrl+X`, `Ctrl+V` |
| Undo, redo | `Ctrl+Z`, `Ctrl+Shift+Z` or `Ctrl+Y` |
| Move by word | `Ctrl+Left`, `Ctrl+Right` |
| Delete by word | `Ctrl+Backspace`, `Ctrl+Delete` |
| Start or end of the line | `Home`, `End` |
| Start or end of the text | `Ctrl+Home`, `Ctrl+End` |

- Pasting into a single-line input replaces newlines and tabs with spaces.
- Consecutive typing, or consecutive Backspace and Delete, is one undo step. A pause longer than 1.5 s or a caret move starts a new step.
- Undo restores the selection. The history keeps 200 steps and is discarded when the application changes the text itself.
- A word wider than the field breaks between characters. `End` on a wrapped line moves to the end of that line. Copied text has no newlines added by wrapping.
- In a multi-line input, `Up` and `Down` keep the horizontal position, and `Home` and `End` act on the displayed line.
- The text being composed by the IME is drawn underlined at the caret. While composing, editing keys are left to the IME.
- The `selection` property of the `input` rule sets the selection color.

## Styles

Style rules define how widgets look. Write them as CSS-like text or set them from C++. Both change the same rules.

- `theme::dark()` and `theme::light()` are built-in themes written in CSS.
- Without a theme, widgets have no background or border.
- A built-in theme and a few C++ calls are enough. You do not have to write CSS.

### 1. CSS

```css
:root { --accent: #ff5fa2; }
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26; border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }
```

- `:root { --accent: ... }` defines a variable. Changing it recolors everything that uses it.
- `button { ... }` applies to every button.
- `background` with two colors is a top-to-bottom gradient.
- `button.neon` applies to buttons with the class `neon`.
- `:hover` selects a state. The states are `hover`, `active`, `focus`, `disabled` and `checked`.

```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");
ui.style.reloadIfChanged();
```

- `addCss(text)` adds the rules in a string. `addFile(path)` adds the rules in a file. Rules added later override earlier ones.
- `reloadIfChanged()` reloads the files that changed. Call it every frame to see saved changes without restarting.
- `ui.style.errors()` lists the errors found while parsing.

| Property | Meaning |
|---|---|
| `background` | One color, or two colors for a gradient |
| `border` | `width color`, for example `1 #444` |
| `radius` | Corner radius |
| `shadow` | `x y blur spread color` |
| `color` | Text color |
| `accent` | Fill color of sliders and the caret |
| `mark` | Color of check marks and arrows |
| `selection` | Text selection color |
| `padding` | `horizontal vertical` |
| `font-size`, `height`, `size`, `spacing` | Font size, height, checkbox size and spacing |
| `transition` | Duration of the state-change animation, for example `0.14` or `200ms` |

- Colors: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(color, 0.5)`, `transparent` and `var(--name)`.
- Widgets: `window`, `title`, `label`, `button`, `checkbox`, `slider`, `input`, `progress`, `separator`, `header`, `scrollbar`, `grip`, `child`, `list` and `item`.
- `scrollbar`: `background` is the track, `accent` is the thumb, `size` is the width. `grip`: `mark` is the dot color.

### 2. C++

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(top, bottom);
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
ui.button("Delete", {.cls = "danger"});
```

- `rule(selector)` returns the rule for a CSS selector. Set its properties directly.
- `setGradient(top, bottom)` sets a top-to-bottom gradient.
- `setAccent(color)` sets the accent color of the theme.
- `setVariable(name, value)` sets a CSS variable.
- `{.cls = "danger"}` gives one widget a class. In CSS, this is `button.danger`.

## OpenGL backend

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* n) { return (void*)SDL_GL_GetProcAddress(n); });
gl.render(ui.render(), ui.fonts, framebuffer_width, framebuffer_height);
```

- `init` takes a function loader. The renderer does not link against OpenGL. Call it once while a GL context is current. For OpenGL ES, pass `{.glsl_version = "#version 300 es"}` as the second argument.
- `render` draws into the bound framebuffer. Pass the framebuffer size in pixels. The renderer restores the GL state it changes.
- With an SDL window, create the backend without a renderer (`sdl3::Backend backend(win)`) and pass `backend.finishFrame(ui)` to `gl.render()`. See `examples/sdl_demo.cpp`.

## Custom backends

A backend draws `DrawData`, a list of triangles, with the font atlas in `ui.fonts`, and fills in `ui.io` every frame. `ui.wantCaptureMouse()` reports whether the UI is using the mouse.

The SDL3 and SDL2 backends do all of the following.

- Set `io.shift` and `io.ctrl` (Cmd on macOS), and forward `Ctrl+A/C/V/X/Z/Y` and the arrow keys with `io.addKey`.
- Keep the Shift and Ctrl state of a key event until the frame that handles it. Otherwise a quick `Ctrl+Z` is lost.
- Forward the composing text with `io.setComposition(text, cursor)` and the committed text with `io.addUtf8`. Clear the composition when the text is committed.
- Start the platform text input (IME) only while `ui.wantTextInput()` is `true`. Place the candidate window at `ui.imeRect()`.
- Connect the clipboard to `io.clipboard_get` and `io.clipboard_set`. Without them, copy and paste works only inside the library.

## Limitations

- The UI does not draw the IME candidate window.
- Word wrap is recalculated every frame, so very long text can be slow.
- Right-to-left text is not supported.
- Combo boxes, tabs, trees and tables are not available.
- Accessibility is not supported.
- Text is not scaled for HiDPI displays and looks soft.
- Only OpenGL is available as a GPU renderer.
- The font atlas has a fixed size of 1024 x 1024.
- There is no built-in default font and no C API.
