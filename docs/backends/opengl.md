[English](opengl.md) | [한국어](opengl.ko.md)

[Documentation](../index.md) / Backends

# OpenGL backend

Drawing `DrawData` with OpenGL 3.3 core or OpenGL ES 3.0.
For developers who draw the UI with OpenGL.

## Contents

- [Overview](#overview)
- [Example](#example)
- [Reference](#reference)

## Overview

`cx::gui::gl::Renderer` (`<cx/gui/backend/opengl.h>`, CMake target `cx::gui_gl`) draws the `DrawData` of the core.

- The header needs no OpenGL header, and the target does not link against an OpenGL library.
- The application passes a function loader to `init`.
- The renderer draws into the bound framebuffer and restores the OpenGL state that it changes.
  It can be called in the middle of an existing frame of an engine.

## Example

```cpp
cx::gui::gl::Renderer gl;
gl.init([](const char* name) { return (void*)SDL_GL_GetProcAddress(name); });
gl.render(ui.render(), ui.fonts, framebuffer_width, framebuffer_height);
```

For an SDL window, use the backend without a renderer.
See [Drawing with another renderer](sdl.md#drawing-with-another-renderer).

## Reference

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
- The output matches the software renderer. `cx_gui_test_gl` checks this. See [Build and test](../development/build-and-test.md#tests).
