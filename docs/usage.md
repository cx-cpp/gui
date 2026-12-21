English | [한국어](usage.ko.md)

[← README](../README.md)

# Usage

| Section | Contents |
|---|---|
| [Fonts](#fonts) | Loading a font |
| [Window](#window) | Scrolling and resizing |
| [Child regions and list boxes](#child-regions-and-list-boxes) | Nested scroll areas, horizontal scrolling |
| [Text input](#text-input) | Single-line and multi-line input, selection, undo, IME |
| [Styling](#styling) | 1.<br>CSS, 2.<br>C++ |
| [OpenGL backend](#opengl-backend) | Drawing with OpenGL |
| [Limitations](#limitations) | What is not supported yet |

## Fonts

No font is bundled with the library.

Load one with `ui.fonts.addFontFromFile(path)`.

To display Korean, add a font that has Hangul.
The demo looks for a system font in `examples/font_search.h`, and `CX_GUI_FONT=/path/font.ttf` selects one explicitly.

## Window

```cpp
ui.begin("Log", {.width = 320, .max_height = 200});
ui.begin("Panel", {.resizable = false});
```

| Code | Description |
|---|---|
| `{.width = 320, .max_height = 200}` | The window is 320 px wide.<br>Its height follows the content up to 200 px; beyond that the content scrolls |
| `{.resizable = false}` | Disables resizing |

- A window can be resized by dragging the **bottom-right corner** (both directions), the **right edge** (width) or the **bottom edge** (height).
  - A direction resized by the user stays fixed; the other direction remains automatic.
  - The minimum size is 160 px wide (`min_width`) and title bar + 40 px tall.
- Scrolling works with the mouse wheel (smooth), by dragging the scrollbar, or by clicking the scrollbar track (jumps to that position).
  - Widgets scrolled out of view are neither drawn nor clickable.
- `ui.cursor()` returns the cursor shape (`Arrow, IBeam, ResizeEW, ResizeNS, ResizeNWSE`).
  - The SDL backends apply it automatically.
- `ui.windowInfo("Title", info)` returns a window's position, size and scroll offsets, for saving and restoring layouts.
- Styles: `scrollbar` (`background` = track, `accent` = thumb, `size` = width, `padding` = margin), `grip` (`mark` = dot colour, `size` = grab area).

## Child regions and list boxes

```cpp
ui.beginChild("log", {0, 120});
for (auto& line : lines) ui.selectable(line.c_str(), false);
ui.endChild();

int sel = -1;
if (ui.listBox("files", sel, names, {.height = 126})) open(names[sel]);
```

| Code | Description |
|---|---|
| `ui.beginChild("log", {0, 120})` | A scroll area inside a window.<br>Width 0 is the full row; height is 120.<br>A scrollbar appears when the content overflows.<br>Any widget can go inside and regions can be nested |
| `ui.selectable(text, selected)` | One selectable row |
| `ui.listBox("files", sel, names, {.height = 126})` | A list box.<br>Returns true when the selection changes |

- **Horizontal scrolling** appears automatically in windows, child regions and multi-line inputs when the content is wider than the view.
  - One wheel notch scrolls 48 px.
  - Use `Shift+wheel` or a horizontal wheel (`io.mouse_wheel_x`) to scroll sideways; in a region that cannot scroll vertically, the plain wheel scrolls sideways too.
- Wheel input goes to the **innermost region under the mouse that can still move** in that direction.
  - At its end, the input passes to the enclosing region.
- A list box takes focus when clicked.
  - After that `Up`, `Down`, `Home` and `End` move the selection, and the selected item is scrolled into view.
- Styles: `child`, `list`, `item` (`item:checked` is the selected row), `scrollbar`.

## Text input

```cpp
ui.inputText("Name", name);
ui.inputMultiline("##notes", text, {.width = -1, .height = 80});
ui.inputMultiline("##code", text, {.width = -1, .height = 150, .wrap = false});
```

| Code | Description |
|---|---|
| `ui.inputText("Name", name)` | Single-line input |
| `ui.inputMultiline("##notes", text, {...})` | Multi-line input.<br>Long lines wrap at word boundaries |
| `{.wrap = false}` | No wrapping; the input scrolls sideways.<br>For code |

| Feature | Behaviour |
|---|---|
| Selection | Mouse drag; double-click selects a word; triple-click selects a paragraph (everything in a single-line input); `Shift+click`; `Shift+arrows` |
| Copy / paste | `Ctrl+A / C / X / V`.<br>Pasting into a single-line input turns newlines and tabs into spaces |
| Undo / redo | `Ctrl+Z` to undo; `Ctrl+Shift+Z` or `Ctrl+Y` to redo.<br>A run of typing, or a run of Backspace/Delete, forms one step (a pause longer than 1.5 s or a caret move ends the run), and undoing restores the selection.<br>History is limited to 200 steps and is discarded if the application changes `value` itself |
| Word wrap | Lines break at word boundaries; a word wider than the field breaks between characters.<br>`End` on a wrapped line stays at the end of that line, and copying never adds newline characters |
| Word-wise editing | `Ctrl+Left/Right`, `Ctrl+Backspace/Delete` |
| Multi-line | `Up`/`Down` remember the horizontal position (in pixels).<br>`Home`/`End` act on the visual line, `Ctrl+Home`/`Ctrl+End` on the whole document |
| Hangul composition | The text being composed (preedit) is drawn underlined at the caret.<br>While composing, editing keys are left to the IME |
| Style | The `selection` colour of `input` |

The SDL3 and SDL2 backends already do all of the following.

A custom backend has to:

- Fill `io.shift` and `io.ctrl` (Cmd on macOS), and forward `Ctrl+A/C/V/X/Z/Y` and the arrow keys with `io.addKey`.
  - The Shift/Ctrl state at the time of a key event must still be visible in the frame that handles it, otherwise a quickly pressed and released `Ctrl+Z` is lost.
- Forward the text being composed with `io.setComposition(text, cursor)` and committed text with `io.addUtf8`, and clear the composition when the text is committed.
- Start the platform's text input (IME) only while `ui.wantTextInput()` is true, and place the candidate window at `ui.imeRect()`.
- Connect the clipboard to `io.clipboard_get` / `io.clipboard_set`.
  - Without it, copy and paste works only inside the library.

## Styling

Every widget gets its look from one rule system.

There are two ways to write the rules, and both change the same rules: 1.

CSS, 2.

C++.
The built-in `theme::dark()` and `theme::light()` are written in CSS, so you do not have to write any CSS yourself: add a built-in theme and change what you want from C++.
Without any theme, widgets have no backgrounds or borders, and only the text and marks are drawn.

### 1. CSS

```css
:root { --accent: #ff5fa2; }
button { radius: 12; padding: 18 8; }
button.neon { background: #1d1136 #140b26; border: 1 #b46bff; shadow: 0 0 14 0 alpha(#b46bff, 0.55); }
button.neon:hover { border-color: #e0b3ff; }
```

| Rule | Description |
|---|---|
| `:root { --accent: ... }` | A variable.<br>Changing one variable recolours everything that uses it |
| `button { radius: 12; padding: 18 8; }` | Rounds every button and sets its padding |
| `background: #1d1136 #140b26` | Two colours make a top-to-bottom gradient |
| `button.neon` | Applies to buttons that have the class `neon` |
| `button.neon:hover` | A state.<br>The states are `hover`, `active`, `focus`, `disabled` and `checked` |

Load CSS from C++:

```cpp
ui.style.addCss(cx::gui::theme::dark());
ui.style.addFile("my_theme.css");
ui.style.reloadIfChanged();
```

| Code | Description |
|---|---|
| `ui.style.addCss(text)` | Adds rules from a string, for example a built-in theme.<br>Rules added later override earlier ones |
| `ui.style.addFile(path)` | Adds rules from a file |
| `ui.style.reloadIfChanged()` | Call it every frame to apply saved changes to the file without restarting |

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

- Colours: `#rgb`, `#rrggbb`, `#rrggbbaa`, `rgba(r,g,b,a)`, `alpha(colour, 0.5)`, `transparent`, `var(--name)`.
- Widget names: `window title label button checkbox slider input progress separator header scrollbar grip child list item`.

### 2. C++

```cpp
ui.style.rule("button:hover").background = cx::gui::Color::hex(0xff0000);
ui.style.rule("slider").setGradient(top, bottom);
ui.style.setAccent(cx::gui::Color::hex(0x2fbf71));
ui.style.setVariable("--radius", "12");
ui.button("Delete", {.cls = "danger"});
```

| Code | Description |
|---|---|
| `ui.style.rule("button:hover").background = ...` | Sets one property of a rule.<br>The selector is the same as in CSS |
| `ui.style.rule("slider").setGradient(top, bottom)` | Sets a top-to-bottom gradient |
| `ui.style.setAccent(colour)` | Sets the accent colour of the theme |
| `ui.style.setVariable("--radius", "12")` | Sets a CSS variable |
| `ui.button("Delete", {.cls = "danger"})` | Gives one widget a class.<br>In CSS it is `button.danger` |

The properties, colours and widget names are the same as in CSS.

## OpenGL backend

`cx::gui::gl::Renderer` draws with OpenGL 3.3 core or OpenGL ES 3.0.

It needs neither GL headers nor a GL library at link time; you only pass a function loader.

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* n) { return (void*)SDL_GL_GetProcAddress(n); });
gl.render(ui.render(), ui.fonts, framebuffer_width, framebuffer_height);
```

| Code | Description |
|---|---|
| `gl.init(loader)` | Call once while a GL context is current.<br>For ES, pass `{.glsl_version = "#version 300 es"}` as the second argument |
| `gl.render(draw_data, fonts, width, height)` | Draws into the bound framebuffer.<br>Pass the size in pixels for HiDPI.<br>The GL state it changes is saved and restored, so it is safe to call inside an engine frame |
| `sdl3::Backend backend(win)` | For an SDL window, create the backend without a renderer and pass `backend.finishFrame(ui)` to `gl.render()`.<br>See `examples/sdl_demo.cpp` |

## Limitations

- Drawing the IME candidate window in the UI (the OS window is used for now)
- Caching the word-wrap computation for very long texts (it is recomputed every frame)
- Bidirectional (RTL) text
- Combo boxes, tabs, trees, tables
- Accessibility
- HiDPI font scaling (text is scaled up and looks soft)
- Vulkan, D3D and Metal backends (only OpenGL is supported)
- Growing the font atlas (fixed at 1024²)
- A built-in default font
- A C ABI
