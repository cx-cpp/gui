#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "cx/gui/window.hpp"

namespace cx::gui {

class Component;

class App {
public:
    App();
    App(std::string title, int width, int height);
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    Ui& open(const std::string& title, int width, int height, const WindowOptions& options = {});
    Ui& open(const std::string& title, int width, int height, std::function<void(Ui&)> build);
    Ui& open(const std::string& title, int width, int height, const WindowOptions& options, std::function<void(Ui&)> build);
    void add(const Component& component);
    bool loadStyle(const std::string& path);
    bool watchStyle(const std::string& path);
    const std::string& styleError() const;
    void run();
    void quit();
    std::size_t windows() const;
    const std::string& error() const;

private:
    struct Entry;
    Entry* find(unsigned window) const;
    bool blocked(const Entry& entry) const;
    void sweep();
    void update(Entry& entry);
    std::vector<std::unique_ptr<Entry>> entries_;
    std::vector<std::shared_ptr<const Component>> components_;
    bool useStyle(const std::string& path, bool watch);
    void applyStyle(Ui& ui);
    std::string title_;
    int width_ = 960;
    int height_ = 640;
    std::string style_path_;
    bool style_watch_ = false;
    mutable std::string style_error_;
    std::string error_;
    bool quit_ = false;
    bool system_quit_ = false;
    bool running_ = false;
};

}  // namespace cx::gui
