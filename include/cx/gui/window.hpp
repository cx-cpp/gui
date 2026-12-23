#pragma once
#include <memory>
#include <string>

#include "cx/gui/cursor.hpp"
#include "cx/gui/event.hpp"

namespace cx::gui {

struct WindowOptions {
    bool resizable = true;
    bool high_dpi = true;
    bool fullscreen = false;
    bool borderless = false;
    bool maximized = false;
    bool always_on_top = false;
    bool transparent = false;
};

struct Size {
    int width = 0;
    int height = 0;
};

class Window {
public:
    Window(const char* title, int width, int height, const WindowOptions& options = {});
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool ok() const;
    const std::string& error() const;
    Size size() const;
    void waitClose();
    bool waitEvent(Event& e);
    bool waitEvent(Event& e, int timeout_ms);
    bool pollEvent(Event& e);

    std::string clipboard() const;
    void setClipboard(const std::string& text);
    void startTextInput();
    void stopTextInput();
    void clearComposition();
    void setCursor(Cursor cursor);
    void setTextArea(float x, float y, float width, float height);

private:
    friend class Renderer;
    void* nativeHandle() const;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace cx::gui
