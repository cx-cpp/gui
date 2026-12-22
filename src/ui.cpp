#include "cx/gui/ui.hpp"

#include <algorithm>

namespace cx::gui {

namespace {

constexpr float kPadding = 8;
constexpr float kGap = 8;
constexpr float kWidgetWidth = 160;
constexpr float kWidgetHeight = 28;
constexpr float kBoxSize = 20;
constexpr float kMarkSize = 12;

constexpr Color kBackground{11, 12, 15, 255};
constexpr Color kIdle{60, 64, 72, 255};
constexpr Color kPressed{40, 44, 52, 255};
constexpr Color kAccent{91, 140, 255, 255};

class Column : public Node {
public:
    void measure() override {
        Node::measure();
        float width = 0;
        float height = 0;
        for (const NodePtr& child : children) {
            width = std::max(width, child->rect.width);
            height += child->rect.height;
        }
        if (!children.empty()) height += kGap * static_cast<float>(children.size() - 1);
        rect.width = width;
        rect.height = height;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        for (const NodePtr& child : children) {
            child->place(x, y);
            y += child->rect.height + kGap;
        }
    }
};

class Button : public Node {
public:
    Button(std::string label, std::function<void()> on_click) : label_(std::move(label)), on_click_(std::move(on_click)) {}

    const std::string& label() const { return label_; }

    void measure() override {
        rect.width = kWidgetWidth;
        rect.height = kWidgetHeight;
    }

    void paint(DrawList& list) const override { list.rect(rect.x, rect.y, rect.width, rect.height, pressed ? kPressed : kIdle); }

    bool clickable() const override { return true; }

    void click() override {
        if (on_click_) on_click_();
    }

private:
    std::string label_;
    std::function<void()> on_click_;
};

class Checkbox : public Node {
public:
    Checkbox(std::string label, bool& value) : label_(std::move(label)), value_(value), shown_(value) {}

    const std::string& label() const { return label_; }

    void measure() override {
        rect.width = kWidgetWidth;
        rect.height = kWidgetHeight;
    }

    void paint(DrawList& list) const override {
        float bx = rect.x + 4;
        float by = rect.y + 4;
        list.rect(bx, by, kBoxSize, kBoxSize, pressed ? kPressed : kIdle);
        if (value_) list.rect(bx + 4, by + 4, kMarkSize, kMarkSize, kAccent);
    }

    bool clickable() const override { return true; }

    void click() override { value_ = !value_; }

    bool changed() const override { return value_ != shown_; }

    void synced() override { shown_ = value_; }

private:
    std::string label_;
    bool& value_;
    bool shown_;
};

}  // namespace

Node::~Node() = default;

void Node::measure() {
    for (const NodePtr& child : children) child->measure();
}

void Node::place(float x, float y) {
    rect.x = x;
    rect.y = y;
    for (const NodePtr& child : children) child->place(x, y);
}

void Node::paint(DrawList& list) const {
    for (const NodePtr& child : children) child->paint(list);
}

bool Node::clickable() const { return false; }

void Node::click() {}

bool Node::changed() const {
    for (const NodePtr& child : children)
        if (child->changed()) return true;
    return false;
}

void Node::synced() {
    for (const NodePtr& child : children) child->synced();
}

Node* Node::hit(float x, float y) {
    for (auto it = children.rbegin(); it != children.rend(); ++it)
        if (Node* found = (*it)->hit(x, y)) return found;
    return clickable() && rect.contains(x, y) ? this : nullptr;
}

NodePtr makeColumn() { return std::make_unique<Column>(); }

void addChild(Node& parent, NodePtr child) { parent.children.push_back(std::move(child)); }

NodePtr button(std::string label, std::function<void()> on_click) { return std::make_unique<Button>(std::move(label), std::move(on_click)); }

NodePtr checkbox(std::string label, bool& value) { return std::make_unique<Checkbox>(std::move(label), value); }

Ui::Ui(Window& window, Renderer& renderer) : window_(window), renderer_(renderer), root_(makeColumn()) {}

void Ui::add(NodePtr node) {
    addChild(*root_, std::move(node));
    layout();
    dirty_ = true;
}

void Ui::layout() {
    root_->measure();
    root_->place(kPadding, kPadding);
}

void Ui::handle(const Event& e) {
    switch (e.type) {
        case EventType::Close:
            closed_ = true;
            break;
        case EventType::Resize:
        case EventType::Expose:
            dirty_ = true;
            break;
        case EventType::MouseDown:
            if (e.button == MouseButton::Left) {
                if (Node* node = root_->hit(e.x, e.y)) {
                    node->pressed = true;
                    pressed_ = node;
                    dirty_ = true;
                }
            }
            break;
        case EventType::MouseUp:
            if (e.button == MouseButton::Left && pressed_) {
                Node* node = pressed_;
                pressed_ = nullptr;
                node->pressed = false;
                if (root_->hit(e.x, e.y) == node) node->click();
                dirty_ = true;
            }
            break;
        default:
            break;
    }
}

bool Ui::needsRedraw() const { return dirty_ || root_->changed(); }

void Ui::paint() {
    layout();
    list_.clear();
    root_->paint(list_);
    renderer_.fill(kBackground.r, kBackground.g, kBackground.b, kBackground.a);
    renderer_.draw(list_);
    renderer_.show();
    root_->synced();
    dirty_ = false;
}

bool Ui::closed() const { return closed_; }

const DrawList& Ui::drawList() const { return list_; }

void Ui::run() {
    paint();
    Event e;
    while (!closed_ && window_.waitEvent(e)) {
        handle(e);
        while (!closed_ && window_.pollEvent(e)) handle(e);
        if (!closed_ && needsRedraw()) paint();
    }
}

}  // namespace cx::gui
