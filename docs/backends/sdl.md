[English](sdl.md) | [한국어](sdl.ko.md)

[Documentation](../index.md) / Backends

# SDL backend

Window, input, IME, clipboard and cursor through SDL3 or SDL2.
For developers who connect gui to an SDL window.

## Contents

- [Overview](#overview)
- [Frame order](#frame-order)
- [Functions](#functions)
- [Drawing with another renderer](#drawing-with-another-renderer)

## Overview

`cx::gui::sdl3::Backend` and `cx::gui::sdl2::Backend` have the same functions.
Switching between SDL3 and SDL2 changes the include and the namespace.

| | SDL3 | SDL2 |
|---|---|---|
| Header | `<cx/gui/backend/sdl3.h>` | `<cx/gui/backend/sdl2.h>` |
| Namespace | `cx::gui::sdl3` | `cx::gui::sdl2` |
| CMake target | `cx::gui_sdl3` | `cx::gui_sdl2` |

The backend does the following:

- Converts SDL events to `ui.io`: mouse, wheel, text, keys and the Shift and Ctrl state.
- Treats `Cmd` as `Ctrl` on macOS.
- Connects the clipboard to the SDL clipboard.
- Applies the cursor shape of `ui.cursor()`.
- Starts and stops the SDL text input while a text field has focus, and places the IME candidate window at the caret.
- Draws `DrawData` with `SDL_Renderer`.

## Frame order

A frame calls the functions in this order:

1. `processEvent(ui, e)` for every SDL event.
2. `newFrame(ui)`, then `ui.newFrame()`.
3. The widget calls.
4. `render(ui)`.

The complete loop is in the example of the [README](../../README.md#example).

## Functions

| Function | Description |
|---|---|
| `Backend(window, renderer = nullptr)` | Creates the backend. Pass a renderer to draw with `render` |
| `processEvent(ui, e)` | Handles one SDL event.<br>Returns `true` if the UI wants the event: the mouse is over a window, a widget is being dragged, or a text field has focus.<br>The application can skip its own handling then |
| `newFrame(ui)` | Sets the display size and the frame time. Sets the Shift and Ctrl state and connects the clipboard.<br>Call it right before `ui.newFrame()` |
| `render(ui)` | Calls `finishFrame`, then draws the UI on top of the renderer content.<br>Without an `SDL_Renderer`, it draws nothing |
| `finishFrame(ui)` | Ends the frame without drawing.<br>Returns the `DrawData`, applies the cursor and updates the text input state |
| `framebufferSize(w, h)` | Size of the drawable area in pixels. It differs from the window size on HiDPI screens |

- A quick `Ctrl+Z` that is released before the next frame still counts. The backend keeps the Shift and Ctrl state of a key event until that frame.
- The SDL2 backend needs SDL 2.0.18 or later because it draws with `SDL_RenderGeometryRaw`.

## Drawing with another renderer

Create the backend without a renderer and draw the data from `finishFrame` yourself.
The following lines draw with OpenGL.
See [OpenGL backend](opengl.md) for the setup of `gl`.

```cpp
cx::gui::sdl3::Backend backend(win);
const cx::gui::DrawData& data = backend.finishFrame(ui);
int w, h;
backend.framebufferSize(w, h);
gl.render(data, ui.fonts, w, h);
```
