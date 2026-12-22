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
constexpr float kBarPad = 4;
constexpr float kPanelPad = 4;
constexpr float kSeparatorHeight = 9;
constexpr float kShortcutGap = 32;

constexpr Color kBackground{11, 12, 15, 255};
constexpr Color kIdle{60, 64, 72, 255};
constexpr Color kHover{75, 80, 90, 255};
constexpr Color kPressed{40, 44, 52, 255};
constexpr Color kAccent{91, 140, 255, 255};
constexpr Color kText{230, 232, 236, 255};
constexpr Color kDim{150, 155, 165, 255};
constexpr Color kBar{24, 26, 32, 255};
constexpr Color kPanel{34, 37, 44, 255};
constexpr Color kBorder{70, 75, 85, 255};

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
        list.rect(rect.x, rect.y, rect.width, rect.height, pressed ? kPressed : hovered ? kHover : kIdle);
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
        list.rect(bx, by, kBoxSize, kBoxSize, pressed ? kPressed : hovered ? kHover : kIdle);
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

class Item : public Node {
public:
    Item(std::string label, std::string shortcut, std::function<void()> on_click)
        : label_(std::move(label)), shortcut_(std::move(shortcut)), on_click_(std::move(on_click)) {}

    void measure(const TextStyle& style) override {
        if (hasFont(style)) {
            rect.width = 2 * kTextPadX + textWidth(style, label_);
            if (!shortcut_.empty()) rect.width += kShortcutGap + textWidth(style, shortcut_);
            rect.height = textHeight(style) + 2 * kTextPadY;
        } else {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
        }
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (pressed || hovered) list.rect(rect.x, rect.y, rect.width, rect.height, pressed ? kPressed : kHover);
        if (!hasFont(style)) return;
        if (!label_.empty()) list.text(*style.font, rect.x + kTextPadX, rect.y + kTextPadY, label_, style.size, kText);
        if (!shortcut_.empty()) {
            float sw = textWidth(style, shortcut_);
            list.text(*style.font, rect.x + rect.width - kTextPadX - sw, rect.y + kTextPadY, shortcut_, style.size, kDim);
        }
    }

    bool clickable() const override { return true; }

    void click() override {
        if (on_click_) on_click_();
    }

private:
    std::string label_;
    std::string shortcut_;
    std::function<void()> on_click_;
};

class Separator : public Node {
public:
    void measure(const TextStyle&) override {
        rect.width = 0;
        rect.height = kSeparatorHeight;
    }

    void paint(DrawList& list, const TextStyle&) const override {
        if (rect.width > 2 * kTextPadX) list.rect(rect.x + kTextPadX, rect.y + (kSeparatorHeight - 1) / 2, rect.width - 2 * kTextPadX, 1, kBorder);
    }
};

class Menu : public Node {
public:
    explicit Menu(std::string title) : title_(std::move(title)) {}

    void measure(const TextStyle& style) override {
        Node::measure(style);
        if (hasFont(style)) {
            rect.width = textWidth(style, title_) + 2 * kTextPadX;
            rect.height = textHeight(style) + 2 * kTextPadY;
        } else {
            rect.width = 80;
            rect.height = kWidgetHeight;
        }
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (pressed || open || hovered) list.rect(rect.x, rect.y, rect.width, rect.height, pressed ? kPressed : open ? kIdle : kHover);
        if (hasFont(style) && !title_.empty()) {
            float tw = textWidth(style, title_);
            list.text(*style.font, rect.x + (rect.width - tw) / 2, rect.y + kTextPadY, title_, style.size, kText);
        }
    }

    Node* hit(float x, float y) override { return rect.contains(x, y) ? this : nullptr; }

    bool clickable() const override { return true; }

    bool opensPopup() const override { return true; }

    void layoutOverlay(const TextStyle& style, const Size& viewport) override {
        float width = rect.width;
        float height = 0;
        for (const NodePtr& entry : children) {
            width = std::max(width, entry->rect.width);
            height += entry->rect.height;
        }
        float view_width = static_cast<float>(viewport.width);
        float x = rect.x;
        if (x + width > view_width) x = std::max(0.f, view_width - width);
        float y = rect.y + rect.height;
        panel_ = Rect{x, y, width, height + 2 * kPanelPad};
        float cy = y + kPanelPad;
        for (const NodePtr& entry : children) {
            entry->place(x, cy);
            entry->rect.width = width;
            cy += entry->rect.height;
        }
        Node::layoutOverlay(style, viewport);
    }

    void paintOverlay(DrawList& list, const TextStyle& style) const override {
        if (!open) return;
        list.rect(panel_.x - 1, panel_.y - 1, panel_.width + 2, panel_.height + 2, kBorder);
        list.rect(panel_.x, panel_.y, panel_.width, panel_.height, kPanel);
        for (const NodePtr& entry : children) entry->paint(list, style);
        Node::paintOverlay(list, style);
    }

    Node* hitOverlay(float x, float y) override {
        if (!open) return nullptr;
        if (Node* found = Node::hitOverlay(x, y)) return found;
        for (auto it = children.rbegin(); it != children.rend(); ++it)
            if ((*it)->clickable() && (*it)->rect.contains(x, y)) return it->get();
        return nullptr;
    }

    bool overlayContains(float x, float y) const override { return open && (panel_.contains(x, y) || Node::overlayContains(x, y)); }

    bool hasOpenPopup() const override { return open || Node::hasOpenPopup(); }

    void closePopups() override {
        open = false;
        Node::closePopups();
    }

private:
    std::string title_;
    Rect panel_;
};

class MenuBar : public Node {
public:
    void measure(const TextStyle& style) override {
        Node::measure(style);
        rect.height = hasFont(style) ? textHeight(style) + 2 * kTextPadY : kWidgetHeight;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        float cx = x + kBarPad;
        for (const NodePtr& child : children) {
            child->place(cx, y);
            cx += child->rect.width;
        }
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        list.rect(rect.x, rect.y, rect.width, rect.height, kBar);
        Node::paint(list, style);
    }
};

}  // namespace

Node::~Node() = default;

bool Node::opensPopup() const { return false; }

void Node::layoutOverlay(const TextStyle& style, const Size& viewport) {
    for (const NodePtr& child : children) child->layoutOverlay(style, viewport);
}

void Node::paintOverlay(DrawList& list, const TextStyle& style) const {
    for (const NodePtr& child : children) child->paintOverlay(list, style);
}

Node* Node::hitOverlay(float x, float y) {
    for (auto it = children.rbegin(); it != children.rend(); ++it)
        if (Node* found = (*it)->hitOverlay(x, y)) return found;
    return nullptr;
}

bool Node::overlayContains(float x, float y) const {
    for (const NodePtr& child : children)
        if (child->overlayContains(x, y)) return true;
    return false;
}

bool Node::hasOpenPopup() const {
    for (const NodePtr& child : children)
        if (child->hasOpenPopup()) return true;
    return false;
}

void Node::closePopups() {
    for (const NodePtr& child : children) child->closePopups();
}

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

NodePtr makeMenuBar() { return std::make_unique<MenuBar>(); }

NodePtr makeMenu(std::string title) { return std::make_unique<Menu>(std::move(title)); }

NodePtr separator() { return std::make_unique<Separator>(); }

NodePtr item(std::string label, std::string shortcut, std::function<void()> on_click) {
    return std::make_unique<Item>(std::move(label), std::move(shortcut), std::move(on_click));
}

NodePtr item(std::string label, std::function<void()> on_click) { return std::make_unique<Item>(std::move(label), std::string(), std::move(on_click)); }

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

void Ui::setMenuBar(NodePtr bar) {
    setHover(nullptr);
    pressed_ = nullptr;
    bar_ = std::move(bar);
    layout();
    dirty_ = true;
}

void Ui::layout() {
    float top = 0;
    if (bar_) {
        Size view = window_.size();
        bar_->measure(style_);
        bar_->place(0, 0);
        bar_->rect.width = static_cast<float>(view.width);
        top = bar_->rect.height;
        bar_->layoutOverlay(style_, view);
    }
    root_->measure(style_);
    root_->place(kPadding, top + kPadding);
}

Node* Ui::pick(float x, float y) {
    if (bar_) {
        if (Node* found = bar_->hitOverlay(x, y)) return found;
        if (bar_->overlayContains(x, y)) return nullptr;
        if (Node* title = bar_->hit(x, y)) return title;
        if (bar_->hasOpenPopup()) return nullptr;
    }
    return root_->hit(x, y);
}

void Ui::activate(Node* node, bool from_overlay) {
    if (node->opensPopup()) {
        bool was_open = node->open;
        if (bar_) bar_->closePopups();
        node->open = !was_open;
    } else {
        node->click();
        if (from_overlay && bar_) bar_->closePopups();
    }
}

void Ui::setHover(Node* node) {
    if (node == hovered_) return;
    if (hovered_) hovered_->hovered = false;
    hovered_ = node;
    if (node) node->hovered = true;
    dirty_ = true;
}

void Ui::handle(const Event& e) {
    if (e.type == EventType::MouseMove || e.type == EventType::MouseDown || e.type == EventType::MouseUp) setHover(pick(e.x, e.y));
    if (e.type == EventType::MouseMove && bar_ && hovered_ && hovered_->opensPopup() && !hovered_->open && bar_->hasOpenPopup()) {
        bar_->closePopups();
        hovered_->open = true;
        dirty_ = true;
    }
    switch (e.type) {
        case EventType::Close:
            closed_ = true;
            break;
        case EventType::Resize:
        case EventType::Expose:
            dirty_ = true;
            break;
        case EventType::MouseLeave:
            setHover(nullptr);
            break;
        case EventType::MouseDown:
            if (e.button == MouseButton::Left) {
                if (Node* node = pick(e.x, e.y)) {
                    node->pressed = true;
                    pressed_ = node;
                    dirty_ = true;
                } else if (bar_ && bar_->hasOpenPopup() && !bar_->overlayContains(e.x, e.y)) {
                    bar_->closePopups();
                    dirty_ = true;
                }
            }
            break;
        case EventType::KeyDown:
            if (e.key == Key::Escape && bar_ && bar_->hasOpenPopup()) {
                bar_->closePopups();
                dirty_ = true;
            }
            break;
        case EventType::MouseUp:
            if (e.button == MouseButton::Left && pressed_) {
                Node* node = pressed_;
                pressed_ = nullptr;
                node->pressed = false;
                if (pick(e.x, e.y) == node) activate(node, bar_ && bar_->hitOverlay(e.x, e.y) == node);
                dirty_ = true;
            }
            break;
        default:
            break;
    }
}

bool Ui::needsRedraw() const { return dirty_ || root_->changed() || (bar_ && bar_->changed()); }

void Ui::paint() {
    layout();
    list_.clear();
    root_->paint(list_, style_);
    if (bar_) {
        bar_->paint(list_, style_);
        bar_->paintOverlay(list_, style_);
    }
    renderer_.fill(kBackground.r, kBackground.g, kBackground.b, kBackground.a);
    renderer_.draw(list_);
    renderer_.show();
    root_->synced();
    if (bar_) bar_->synced();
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
