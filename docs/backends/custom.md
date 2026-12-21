[English](custom.md) | [한국어](custom.ko.md)

[Documentation](../index.md) / Backends

# Custom backends

The data that a backend receives and the input that it must provide.
For developers who connect gui to a window system or a renderer that is not included.

## Contents

- [Overview](#overview)
- [Draw data](#draw-data)
- [Input and IME](#input-and-ime)
- [Core and backend](#core-and-backend)

## Overview

A backend has two jobs:

- Fill `ui.io` every frame before `ui.newFrame()`.
- Draw the `DrawData` that `ui.render()` returns, with the font atlas in `ui.fonts`.

The core has no window or graphics API dependency.
The backends in this repository are the reference: [SDL backend](sdl.md) and [OpenGL backend](opengl.md).

## Draw data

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

## Input and IME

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

## Core and backend

| Task | Core | Backend |
|---|---|---|
| Wheel | Decides the direction. For example, `Shift` and the wheel scroll sideways | Forwards the wheel values |
| Cursor shape | Chooses it with `ui.cursor()` | Applies it to the window |
| IME composition | Draws the composing text in the text field | Receives it from the platform and sends it with `setComposition` |
| Text input state and candidate window | Reports `wantTextInput()` and `imeRect()` | Starts and stops the text input and places the window |
| Clipboard | Calls `clipboard_get` and `clipboard_set` | Connects them to the system clipboard |
| Undo and redo | Keeps the history | Sends `Ctrl+Z` and `Ctrl+Y` as keys |
