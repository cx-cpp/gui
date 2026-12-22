#pragma once
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "cx/gui/draw.hpp"
#include "cx/gui/event.hpp"
#include "cx/gui/font.hpp"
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

struct TextStyle {
    const Font* font = nullptr;
    int size = 16;
};

class Node;
using NodePtr = std::unique_ptr<Node>;

class Node {
public:
    virtual ~Node();

    Rect rect;
    bool pressed = false;
    bool hovered = false;
    bool open = false;
    std::vector<NodePtr> children;

    virtual void measure(const TextStyle& style);
    virtual void place(float x, float y);
    virtual void paint(DrawList& list, const TextStyle& style) const;
    virtual bool clickable() const;
    virtual void click();
    virtual bool changed() const;
    virtual void synced();
    virtual Node* hit(float x, float y);

    virtual bool opensPopup() const;
    virtual void layoutOverlay(const TextStyle& style, const Size& viewport);
    virtual void paintOverlay(DrawList& list, const TextStyle& style) const;
    virtual Node* hitOverlay(float x, float y);
    virtual bool overlayContains(float x, float y) const;
    virtual bool hasOpenPopup() const;
    virtual void closePopups();
};

NodePtr makeColumn();
NodePtr makeRow();
void addChild(Node& parent, NodePtr child);
NodePtr button(std::string label, std::function<void()> on_click);
NodePtr checkbox(std::string label, bool& value);

NodePtr makeMenuBar();
NodePtr makeMenu(std::string title);
NodePtr separator();
NodePtr item(std::string label, std::string shortcut, std::function<void()> on_click);
NodePtr item(std::string label, std::function<void()> on_click);

template <class... Children>
NodePtr column(Children... children) {
    static_assert((std::is_same_v<Children, NodePtr> && ...), "column() takes widgets");
    NodePtr node = makeColumn();
    (addChild(*node, std::move(children)), ...);
    return node;
}

template <class... Children>
NodePtr row(Children... children) {
    static_assert((std::is_same_v<Children, NodePtr> && ...), "row() takes widgets");
    NodePtr node = makeRow();
    (addChild(*node, std::move(children)), ...);
    return node;
}

template <class... Menus>
NodePtr menuBar(Menus... menus) {
    static_assert((std::is_same_v<Menus, NodePtr> && ...), "menuBar() takes menus");
    NodePtr node = makeMenuBar();
    (addChild(*node, std::move(menus)), ...);
    return node;
}

template <class... Entries>
NodePtr menu(std::string title, Entries... entries) {
    static_assert((std::is_same_v<Entries, NodePtr> && ...), "menu() takes items");
    NodePtr node = makeMenu(std::move(title));
    (addChild(*node, std::move(entries)), ...);
    return node;
}

class Ui {
public:
    Ui(Window& window, Renderer& renderer);
    Ui(const Ui&) = delete;
    Ui& operator=(const Ui&) = delete;

    void setFont(const Font& font, int size = 16);
    void add(NodePtr node);
    void setMenuBar(NodePtr bar);
    void run();

    void handle(const Event& e);
    bool needsRedraw() const;
    void paint();
    bool closed() const;
    const DrawList& drawList() const;

private:
    void layout();
    void setHover(Node* node);
    Node* pick(float x, float y);
    void activate(Node* node, bool from_overlay);

    Window& window_;
    Renderer& renderer_;
    NodePtr root_;
    NodePtr bar_;
    DrawList list_;
    TextStyle style_;
    Node* pressed_ = nullptr;
    Node* hovered_ = nullptr;
    bool dirty_ = true;
    bool closed_ = false;
};

}  // namespace cx::gui
