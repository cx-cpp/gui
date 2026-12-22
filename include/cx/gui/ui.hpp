#pragma once
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "cx/gui/draw.hpp"
#include "cx/gui/event.hpp"
#include "cx/gui/renderer.hpp"
#include "cx/gui/window.hpp"

namespace cx::gui {

struct Rect {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;

    bool contains(float px, float py) const { return px >= x && py >= y && px < x + width && py < y + height; }
};

class Node;
using NodePtr = std::unique_ptr<Node>;

class Node {
public:
    virtual ~Node();

    Rect rect;
    bool pressed = false;
    std::vector<NodePtr> children;

    virtual void measure();
    virtual void place(float x, float y);
    virtual void paint(DrawList& list) const;
    virtual bool clickable() const;
    virtual void click();
    virtual bool changed() const;
    virtual void synced();
    Node* hit(float x, float y);
};

NodePtr makeColumn();
void addChild(Node& parent, NodePtr child);
NodePtr button(std::string label, std::function<void()> on_click);
NodePtr checkbox(std::string label, bool& value);

template <class... Children>
NodePtr column(Children... children) {
    static_assert((std::is_same_v<Children, NodePtr> && ...), "column() takes widgets");
    NodePtr node = makeColumn();
    (addChild(*node, std::move(children)), ...);
    return node;
}

class Ui {
public:
    Ui(Window& window, Renderer& renderer);
    Ui(const Ui&) = delete;
    Ui& operator=(const Ui&) = delete;

    void add(NodePtr node);
    void run();

    void handle(const Event& e);
    bool needsRedraw() const;
    void paint();
    bool closed() const;
    const DrawList& drawList() const;

private:
    void layout();

    Window& window_;
    Renderer& renderer_;
    NodePtr root_;
    DrawList list_;
    Node* pressed_ = nullptr;
    bool dirty_ = true;
    bool closed_ = false;
};

}  // namespace cx::gui
