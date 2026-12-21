#pragma once
// OpenGL 3.3 core / OpenGL ES 3.0 renderer for cx::gui::DrawData.
//
// Needs no GL headers and no GL library at link time: you pass a function loader
// (SDL_GL_GetProcAddress, glfwGetProcAddress, eglGetProcAddress, wglGetProcAddress, ...).
// It draws into whatever framebuffer is bound and restores every piece of GL state it touches,
// so it can be dropped into an existing engine frame.
#include <memory>
#include <string>

#include "cx/gui/context.h"

namespace cx::gui::gl {

using GetProc = void* (*)(const char* name);

struct Options {
    // "#version 330 core" (default) or "#version 300 es".
    const char* glsl_version = "#version 330 core";
    // Atlas sampling. Nearest keeps text crisp at 1x and matches the CPU rasteriser exactly;
    // linear looks smoother when the framebuffer is larger than the UI (HiDPI).
    bool linear_filter = false;
};

class Renderer {
public:
    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // A GL context must be current. Returns false (see error()) if a function is missing or a shader fails.
    bool init(GetProc get_proc, const Options& opts = {});
    // Frees the GL objects. The context must still be current. Also called by the destructor
    // (which then needs the context current too; call shutdown() yourself when that is not guaranteed).
    void shutdown();
    bool ready() const;
    const std::string& error() const;

    // Draws `data` into the bound framebuffer, which is `fb_width` x `fb_height` pixels.
    // data.display_size is mapped onto the whole framebuffer, so HiDPI works without any extra scaling:
    // pass the framebuffer size in pixels while the UI keeps working in window coordinates.
    void render(const DrawData& data, const FontAtlas& atlas, int fb_width, int fb_height);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace cx::gui::gl
