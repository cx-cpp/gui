#pragma once
// An OS window. The implementation is in cx::gui_sdl3 (SDL3); this header does not include SDL.
//  - Creates the window and starts SDL's video subsystem; the destructor closes the window and stops it again.
//  - Destroy anything made from the window (SDL_Renderer, sdl3::Backend) before the Window itself.
#include <memory>
#include <string>

namespace cx::gui {

struct WindowOptions {
    const char* title = "gui";
    int width = 640;
    int height = 480;
    bool resizable = true;
    bool high_dpi = true;  // use the real pixel size on HiDPI screens (see sdl3::Backend::framebufferSize())
};

class Window {
public:
    explicit Window(const WindowOptions& options = {});
    Window(const char* title, int width, int height) : Window(WindowOptions{.title = title, .width = width, .height = height}) {}
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool ok() const;                  // false if SDL or the window could not be started; see error()
    const std::string& error() const;
    // The SDL_Window*. Use sdl3::sdlWindow(window) from <cx/gui/backend/sdl3.h> to get the typed pointer.
    void* handle() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace cx::gui
