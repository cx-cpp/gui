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
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    Ui& open(const std::string& title, int width, int height, const WindowOptions& options = {});
    Ui& open(const std::string& title, int width, int height, std::function<void(Ui&)> build);
    Ui& open(const std::string& title, int width, int height, const WindowOptions& options, std::function<void(Ui&)> build);
    void add(const Component& component);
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
    std::string error_;
    bool quit_ = false;
    bool system_quit_ = false;
    bool running_ = false;
};

}  // namespace cx::gui
