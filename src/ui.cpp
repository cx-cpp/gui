#include "cx/gui/ui.hpp"

#include <algorithm>

namespace cx::gui {

namespace {

constexpr float kPadding = 8;
constexpr float kGap = 8;
constexpr float kWidgetWidth = 160;
constexpr float kWidgetHeight = 28;
constexpr float kBoxSize = 20;
constexpr float kBoxMargin = 4;
constexpr float kBoxGap = 8;
constexpr float kTextPadX = 12;
constexpr float kTextPadY = 6;
constexpr float kMarkSize = 12;

constexpr Color kBackground{11, 12, 15, 255};
constexpr Color kIdle{60, 64, 72, 255};
constexpr Color kPressed{40, 44, 52, 255};
constexpr Color kAccent{91, 140, 255, 255};
constexpr Color kText{230, 232, 236, 255};

bool hasFont(const TextStyle& s) { return s.font && s.font->ok(); }

float textWidth(const TextStyle& s, const std::string& text) { return hasFont(s) ? s.font->measure(text, s.size) : 0; }

float textHeight(const TextStyle& s) { return hasFont(s) ? s.font->lineHeight(s.size) : 0; }

class Column : public Node {
public:
    void measure(const TextStyle& style) override {
        Node::measure(style);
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

class Row : public Node {
public:
    void measure(const TextStyle& style) override {
        Node::measure(style);
        float width = 0;
        float height = 0;
        for (const NodePtr& child : children) {
            width += child->rect.width;
            height = std::max(height, child->rect.height);
        }
        if (!children.empty()) width += kGap * static_cast<float>(children.size() - 1);
        rect.width = width;
        rect.height = height;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        for (const NodePtr& child : children) {
            child->place(x, y);
            x += child->rect.width + kGap;
        }
    }
};

class Button : public Node {
public:
    Button(std::string label, std::function<void()> on_click) : label_(std::move(label)), on_click_(std::move(on_click)) {}

    const std::string& label() const { return label_; }

    void measure(const TextStyle& style) override {
        if (hasFont(style)) {
            rect.width = textWidth(style, label_) + 2 * kTextPadX;
            rect.height = textHeight(style) + 2 * kTextPadY;
        } else {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
        }
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        list.rect(rect.x, rect.y, rect.width, rect.height, pressed ? kPressed : kIdle);
        if (hasFont(style) && !label_.empty()) {
            float tw = textWidth(style, label_);
            list.text(*style.font, rect.x + (rect.width - tw) / 2, rect.y + kTextPadY, label_, style.size, kText);
        }
    }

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

    void measure(const TextStyle& style) override {
        if (hasFont(style)) {
            rect.width = kBoxMargin + kBoxSize + kBoxGap + textWidth(style, label_) + kBoxMargin;
            rect.height = textHeight(style) + 2 * kTextPadY;
        } else {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
        }
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        float bx = rect.x + kBoxMargin;
        float by = rect.y + (rect.height - kBoxSize) / 2;
        list.rect(bx, by, kBoxSize, kBoxSize, pressed ? kPressed : kIdle);
        if (value_) list.rect(bx + 4, by + 4, kMarkSize, kMarkSize, kAccent);
        if (hasFont(style) && !label_.empty())
            list.text(*style.font, bx + kBoxSize + kBoxGap, rect.y + kTextPadY, label_, style.size, kText);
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

void Node::measure(const TextStyle& style) {
    for (const NodePtr& child : children) child->measure(style);
}

void Node::place(float x, float y) {
    rect.x = x;
    rect.y = y;
    for (const NodePtr& child : children) child->place(x, y);
}

void Node::paint(DrawList& list, const TextStyle& style) const {
    for (const NodePtr& child : children) child->paint(list, style);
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

NodePtr makeRow() { return std::make_unique<Row>(); }

void addChild(Node& parent, NodePtr child) { parent.children.push_back(std::move(child)); }

NodePtr button(std::string label, std::function<void()> on_click) { return std::make_unique<Button>(std::move(label), std::move(on_click)); }

NodePtr checkbox(std::string label, bool& value) { return std::make_unique<Checkbox>(std::move(label), value); }

Ui::Ui(Window& window, Renderer& renderer) : window_(window), renderer_(renderer), root_(makeColumn()) {}

void Ui::setFont(const Font& font, int size) {
    style_.font = &font;
    style_.size = size;
    layout();
    dirty_ = true;
}

void Ui::add(NodePtr node) {
    addChild(*root_, std::move(node));
    layout();
    dirty_ = true;
}

void Ui::layout() {
    root_->measure(style_);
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
    root_->paint(list_, style_);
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
