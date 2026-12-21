#pragma once
// An OS window (cx::gui::sdl::Window). The implementation is in cx::gui_sdl3 (SDL3); this header does not include SDL.
//  - Creates the window and starts SDL's video subsystem; the destructor closes the window and stops it again.
//  - Destroy anything made from the window (SDL_Renderer, sdl::Backend) before the Window itself.
#include <memory>
#include <string>

namespace cx::gui::sdl {

// On/off settings applied when the window is created. Write only the ones that differ from the default:
//   Window window("tool", 1280, 720, {.borderless = true, .maximized = true});
struct WindowOptions {
    bool resizable = true;
    bool high_dpi = true;  // use the real pixel size on HiDPI screens (see sdl::Backend::framebufferSize())
    bool fullscreen = false;
    bool borderless = false;
    bool maximized = false;
    bool always_on_top = false;
    bool transparent = false;
};

class Window {
public:
    Window(const char* title, int width, int height, const WindowOptions& options = {});
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool ok() const;                  // false if SDL or the window could not be started; see error()
    const std::string& error() const;
    // The SDL_Window*. Use sdl::sdlWindow(window) from <cx/gui/backend/sdl3.h> to get the typed pointer.
    void* handle() const;

    void setPosition(int x, int y);
    void setMinSize(int width, int height);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace cx::gui::sdl
