#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "cx/gui/cursor.hpp"
#include "cx/gui/event.hpp"

namespace cx::gui {

class App;
class Poster;
class Ui;

struct WindowOptions {
    bool resizable = true;
    bool high_dpi = true;
    bool fullscreen = false;
    bool borderless = false;
    bool maximized = false;
    bool always_on_top = false;
    bool transparent = false;
    Ui* parent = nullptr;
    bool modal = false;
};

struct FileFilter {
    std::string name;
    std::string pattern;
};

namespace detail {
enum class FileDialog { Open, OpenMany, Save, Folder };
}  // namespace detail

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
    std::string title() const;
    bool resizable() const;
    bool maximized() const;
    void minimize();
    void toggleMaximize();
    void waitClose();
    bool waitEvent(Event& e);
    bool waitEvent(Event& e, int timeout_ms);
    bool pollEvent(Event& e);

    std::string clipboard() const;
    void setClipboard(const std::string& text);
    void startTextInput();
    void stopTextInput();
    void clearComposition();
    void setCursor(detail::Cursor cursor);
    void setTextArea(float x, float y, float width, float height);
    void showFileDialog(detail::FileDialog kind, const std::vector<FileFilter>& filters, const std::string& location, std::function<void(std::vector<std::string>)> done);

private:
    friend class App;
    friend class Poster;
    friend class Renderer;
    friend class Ui;
    friend struct FrameProbe;
    enum class FramePart { Content, Title, TopLeft, Top, TopRight, Right, BottomRight, Bottom, BottomLeft, Left };
    using FrameTest = std::function<FramePart(float x, float y)>;
    void setFrame(FrameTest test);
    enum class Corners { System, Square, Small, Round };
    struct FrameLook {
        Corners corners = Corners::System;
        bool shadow = false;
        bool operator==(const FrameLook&) const = default;
    };
    void setFrameLook(const FrameLook& look);
    void* nativeHandle() const;
    struct Routed {
        Event event;
        unsigned window = 0;
        bool quit = false;
    };
    Window(const char* title, int width, int height, const WindowOptions& options, int x, int y);
    static bool waitAny(Routed& out, int timeout_ms);
    static void watchLive(std::function<void(unsigned window)> update);
    static void wake(unsigned window);
    std::string state() const;
    bool restoreState(const std::string& text);
    static bool darkTheme();
    static void forceTheme(int theme);
    unsigned id() const;
    bool position(int& x, int& y) const;
    void applyCursor();
    void raise();
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace cx::gui
