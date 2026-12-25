#pragma once
#include <memory>
#include <string>

#include "cx/gui/draw.hpp"
#include "cx/gui/window.hpp"

namespace cx::gui {

class Renderer {
public:
    explicit Renderer(const Window& window);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool ok() const;
    const std::string& error() const;
    void fill(int r, int g, int b, int a = 255);
    void draw(const detail::DrawList& list);
    void show();
    Color pixel(int x, int y) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace cx::gui
