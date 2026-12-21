#pragma once
// The renderer that sdl::Backend draws with (cx::gui::sdl::Renderer). The implementation is in cx::gui_sdl3 (SDL3);
// this header does not include SDL.
//  - Creates a renderer for a Window; the destructor destroys it.
//  - Keep the Window alive while the Renderer exists. Destroy the Backend before the Renderer.
#include <memory>
#include <string>

#include "cx/gui/window.h"

namespace cx::gui::sdl {

class Renderer {
public:
    // driver: the name of an SDL render driver, for example "software". nullptr lets SDL choose.
    explicit Renderer(const Window& window, const char* driver = nullptr);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool ok() const;  // false if the window is not valid or the renderer could not be created; see error()
    const std::string& error() const;
    // The SDL_Renderer*. Use sdl::sdlRenderer(renderer) from <cx/gui/backend/sdl3.h> to get the typed pointer.
    void* handle() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace cx::gui::sdl
