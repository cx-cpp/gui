#include "cx/gui/ui.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iterator>

#include "box.hpp"
#include "css.hpp"
#include "style.hpp"

namespace cx::gui {

namespace {

struct Shortcut {
    Key key = Key::None;
    bool ctrl = false;
    bool shift = false;
    bool alt = false;

    bool matches(const Event& e) const { return key != Key::None && e.key == key && e.ctrl == ctrl && e.shift == shift && e.alt == alt; }
};

Key keyFromName(const std::string& name) {
    auto offset = [](Key first, int n) { return static_cast<Key>(static_cast<int>(first) + n); };
    if (name.size() == 1) {
        char c = name[0];
        if (c >= 'a' && c <= 'z') return offset(Key::A, c - 'a');
        if (c >= '0' && c <= '9') return offset(Key::Num0, c - '0');
    }
    for (int i = 1; i <= 12; ++i)
        if (name == "f" + std::to_string(i)) return offset(Key::F1, i - 1);
    static const std::pair<const char*, Key> names[] = {
        {"esc", Key::Escape},     {"escape", Key::Escape},     {"enter", Key::Enter}, {"tab", Key::Tab},     {"backspace", Key::Backspace},
        {"del", Key::Delete},     {"delete", Key::Delete},     {"left", Key::Left},   {"right", Key::Right}, {"up", Key::Up},
        {"down", Key::Down},      {"home", Key::Home},         {"end", Key::End},     {"pageup", Key::PageUp}, {"pagedown", Key::PageDown},
        {"insert", Key::Insert},  {"space", Key::Space},       {"-", Key::Minus},     {"=", Key::Equal},     {",", Key::Comma},
        {".", Key::Period},       {"/", Key::Slash},
    };
    for (const auto& [text, key] : names)
        if (name == text) return key;
    return Key::None;
}

Shortcut parseShortcut(const std::string& text) {
    Shortcut s;
    std::string part;
    auto finish = [&] {
        if (part == "ctrl")
            s.ctrl = true;
        else if (part == "shift")
            s.shift = true;
        else if (part == "alt")
            s.alt = true;
        else if (s.key != Key::None || (s.key = keyFromName(part)) == Key::None)
            return false;
        part.clear();
        return true;
    };
    for (char c : text) {
        if (c == '+') {
            if (!finish()) return Shortcut{};
        } else if (c != ' ') {
            part += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }
    return finish() ? s : Shortcut{};
}

bool owns(const Node& node, const Node* target) {
    if (&node == target) return true;
    for (const NodePtr& child : node.children)
        if (owns(*child, target)) return true;
    return false;
}

bool reachable(const Node& node, const Node* target) {
    if (!node.isEnabled() || node.layout.hidden) return false;
    if (&node == target) return true;
    for (const NodePtr& child : node.children)
        if (reachable(*child, target)) return true;
    return false;
}

void collectFocusable(Node& node, std::vector<Node*>& out) {
    if (!node.isEnabled() || node.layout.hidden) return;
    if (node.focusable()) out.push_back(&node);
    for (const NodePtr& child : node.children) collectFocusable(*child, out);
}

float textTop(const Node& node, const TextStyle& style) {
    Edges pad = node.padding();
    return node.rect.y + pad.top + (node.rect.height - pad.top - pad.bottom - textHeight(style)) / 2;
}

class Button : public Node {
public:
    Button(std::string label, std::function<void()> on_click) : label_(std::move(label)), on_click_(std::move(on_click)) {}

    const std::string& label() const { return label_; }

    void measure(const TextStyle& style) override {
        if (hasFont(style)) {
            Edges pad = padding();
            rect.width = textWidth(style, label_) + pad.left + pad.right;
            rect.height = textHeight(style) + pad.top + pad.bottom;
        } else {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
        }
    }

    const char* type() const override { return "button"; }

    Edges defaultPadding() const override { return Edges{kTextPadY, kTextPadX, kTextPadY, kTextPadX}; }

    void paint(DrawList& list, const TextStyle& style) const override {
        list.rect(rect.x, rect.y, rect.width, rect.height, disabled ? kIdle : pressed ? kPressed : hovered ? kHover : kIdle);
        if (hasFont(style) && !label_.empty()) {
            Edges pad = padding();
            float tw = textWidth(style, label_);
            list.text(*style.font, rect.x + pad.left + (rect.width - pad.left - pad.right - tw) / 2, textTop(*this, style), label_, style.size, disabled ? kDisabled : kText);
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

class Label : public Node {
public:
    explicit Label(std::vector<LabelPart> parts) : parts_(std::move(parts)), shown_(text()) {}

    const char* type() const override { return "label"; }

    Edges defaultPadding() const override { return Edges{kTextPadY, 0, kTextPadY, 0}; }

    void measure(const TextStyle& style) override {
        if (hasFont(style)) {
            Edges pad = padding();
            rect.width = textWidth(style, text()) + pad.left + pad.right;
            rect.height = textHeight(style) + pad.top + pad.bottom;
        } else {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
        }
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        std::string line = text();
        if (hasFont(style) && !line.empty()) list.text(*style.font, rect.x + padding().left, textTop(*this, style), line, style.size, disabled ? kDisabled : kText);
    }

    bool changed() const override { return text() != shown_; }

    void synced() override { shown_ = text(); }

private:
    std::string text() const {
        std::string line;
        for (const LabelPart& part : parts_) line += part();
        return line;
    }

    std::vector<LabelPart> parts_;
    std::string shown_;
};

class Checkbox : public Node {
public:
    Checkbox(std::string label, bool& value) : label_(std::move(label)), value_(value), shown_(value) {}

    const char* type() const override { return "checkbox"; }

    bool checked() const override { return value_; }

    Edges defaultPadding() const override { return Edges{kTextPadY, kBoxMargin, kTextPadY, kBoxMargin}; }

    const std::string& label() const { return label_; }

    void measure(const TextStyle& style) override {
        if (hasFont(style)) {
            Edges pad = padding();
            rect.width = pad.left + kBoxSize + kBoxGap + textWidth(style, label_) + pad.right;
            rect.height = textHeight(style) + pad.top + pad.bottom;
        } else {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
        }
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        float bx = rect.x + padding().left;
        float by = rect.y + (rect.height - kBoxSize) / 2;
        list.rect(bx, by, kBoxSize, kBoxSize, disabled ? kIdle : pressed ? kPressed : hovered ? kHover : kIdle);
        if (value_) list.rect(bx + 4, by + 4, kMarkSize, kMarkSize, disabled ? kDisabled : kAccent);
        if (hasFont(style) && !label_.empty())
            list.text(*style.font, bx + kBoxSize + kBoxGap, textTop(*this, style), label_, style.size, disabled ? kDisabled : kText);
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

class Scroll : public Node {
public:
    Scroll(float height, NodePtr content) : view_(std::max(0.f, height)) { addChild(*this, std::move(content)); }

    const char* type() const override { return "scroll"; }

    bool shrinks(bool vertical) const override { return vertical; }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        Node* child = content();
        float width = child ? child->resolve(child->layout.width, -1, child->natural_width) : 0;
        content_ = child ? child->heightFor(width) : 0;
        rect.height = std::min(view_, content_);
        rect.width = width + (content_ > view_ ? kGap + kScrollBar : 0);
    }

    float heightFor(float width) override {
        Node* child = content();
        if (!child || width == natural_width) return natural_height;
        return std::min(view_, contentHeight(*child, width, view_));
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Node* child = content();
        content_ = child ? contentHeight(*child, rect.width, rect.height) : 0;
        clampOffset();
        if (!child) return;
        child->rect.width = childWidth(*child, rect.width - (overflows() ? kGap + kScrollBar : 0));
        child->rect.height = content_;
        child->place(x, std::round(y - offset_));
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (!overflows()) {
            Node::paint(list, style);
            return;
        }
        list.pushClip(rect.x, rect.y, rect.width, rect.height);
        Node::paint(list, style);
        Rect t = thumb();
        list.rect(t.x, rect.y, t.width, rect.height, kBar);
        list.rect(t.x, t.y, t.width, t.height, disabled ? kIdle : pressed ? kAccent : hovered ? kHover : kIdle);
        list.popClip();
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden) return nullptr;
        if (overflows()) {
            if (!rect.contains(x, y)) return nullptr;
            if (x >= rect.x + rect.width - kScrollBar) return this;
        }
        return Node::hit(x, y);
    }

    bool changed() const override { return offset_ != shown_offset_ || Node::changed(); }

    void synced() override {
        shown_offset_ = offset_;
        Node::synced();
    }

    void press(float, float y, int, bool) override {
        Rect t = thumb();
        grab_ = y >= t.y && y < t.y + t.height ? y - t.y : t.height / 2;
        drag(0, y);
    }

    void drag(float, float y) override {
        float room = rect.height - thumb().height;
        if (room <= 0) return;
        offset_ = (y - grab_ - rect.y) / room * maxOffset();
        clampOffset();
    }

    bool wheel(float x, float y, float amount) override {
        if (overflows() && !rect.contains(x, y)) return false;
        if (Node::wheel(x, y, amount)) return true;
        return moveTo(offset_ + amount);
    }

    bool reveal(const Node* target) override {
        if (Node::reveal(target)) return true;
        bool inside = false;
        for (const NodePtr& child : children) inside = inside || owns(*child, target);
        if (!inside) return false;
        const Rect& r = target->rect;
        if (r.y < rect.y + margin_ || r.height + 2 * margin_ > rect.height) return moveTo(offset_ + r.y - rect.y - margin_);
        if (r.y + r.height > rect.y + rect.height - margin_) return moveTo(offset_ + r.y + r.height - rect.y - rect.height + margin_);
        return false;
    }

protected:
    Node* content() const { return children.empty() || children.front()->layout.hidden ? nullptr : children.front().get(); }

    static float childWidth(const Node& child, float room) {
        room = std::max(0.f, room);
        return child.resolve(child.layout.width, room, child.stretches() ? room : child.natural_width);
    }

    static float contentHeight(Node& child, float width, float limit) {
        float height = child.heightFor(childWidth(child, width));
        return height > limit ? child.heightFor(childWidth(child, width - kGap - kScrollBar)) : height;
    }

    bool overflows() const { return content_ > rect.height + 0.01f; }

    float maxOffset() const { return overflows() ? content_ - rect.height : 0; }

    void clampOffset() { offset_ = std::clamp(offset_, 0.f, maxOffset()); }

    float view_ = 0;
    float content_ = 0;
    float offset_ = 0;
    float margin_ = 0;

private:
    bool moveTo(float offset) {
        float before = offset_;
        offset_ = offset;
        clampOffset();
        return offset_ != before;
    }

    Rect thumb() const {
        float height = std::min(rect.height, std::max(kScrollThumb, rect.height * rect.height / content_));
        float room = rect.height - height;
        float at = maxOffset() > 0 ? offset_ / maxOffset() : 0;
        return Rect{rect.x + rect.width - kScrollBar, rect.y + room * at, kScrollBar, height};
    }

    float shown_offset_ = 0;
    float grab_ = 0;
};

class Root : public Box {
public:
    Root() : Box("window", false) {}

    Edges defaultPadding() const override { return Edges{kPadding, kPadding, kPadding, kPadding}; }
};

class Page : public Scroll {
public:
    explicit Page(NodePtr content) : Scroll(0, std::move(content)) { margin_ = kPadding; }

    void setView(float width, float height) {
        width_ = width;
        height_ = height;
    }

    void measure(const TextStyle& style) override { Node::measure(style); }

    void place(float x, float y) override {
        rect = Rect{x, y, width_, height_};
        Node& child = *children.front();
        float width = width_;
        content_ = child.heightFor(width);
        if (height_ <= 0) rect.height = content_;
        if (overflows()) content_ = child.heightFor(width -= kScrollBar);
        clampOffset();
        child.rect.width = std::max(0.f, width);
        child.rect.height = std::max(content_, rect.height);
        child.place(x, std::round(y - offset_));
    }

private:
    float width_ = 0;
    float height_ = 0;
};

class Entry : public Node {
public:
    float indent = 0;

    virtual void setWidth(float width) { rect.width = width; }

protected:
    void paintRow(DrawList& list, const TextStyle& style, const std::string& label, const std::string& right) const {
        if (!disabled && (pressed || open || hovered))
            list.rect(rect.x, rect.y, rect.width, rect.height, pressed ? kPressed : kHover);
        if (!hasFont(style)) return;
        float y = rect.y + kTextPadY;
        if (!label.empty()) list.text(*style.font, rect.x + kTextPadX + indent, y, label, style.size, disabled ? kDisabled : kText);
        if (!right.empty())
            list.text(*style.font, rect.x + rect.width - kTextPadX - textWidth(style, right), y, right, style.size, disabled ? kDisabled : kDim);
    }

    void measureRow(const TextStyle& style, const std::string& label, const std::string& right) {
        if (hasFont(style)) {
            rect.width = 2 * kTextPadX + indent + textWidth(style, label);
            if (!right.empty()) rect.width += kShortcutGap + textWidth(style, right);
            rect.height = textHeight(style) + 2 * kTextPadY;
        } else {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
        }
    }
};

class Item : public Entry {
public:
    Item(std::string label, std::string shortcut, std::function<void()> on_click)
        : label_(std::move(label)), shortcut_(std::move(shortcut)), keys_(parseShortcut(shortcut_)), on_click_(std::move(on_click)) {}

    void measure(const TextStyle& style) override { measureRow(style, label_, shortcut_); }

    void paint(DrawList& list, const TextStyle& style) const override { paintRow(list, style, label_, shortcut_); }

    bool clickable() const override { return true; }

    void click() override {
        auto run = on_click_;
        if (run) run();
    }

    Node* findShortcut(const Event& e) override { return isEnabled() && keys_.matches(e) ? this : nullptr; }

private:
    std::string label_;
    std::string shortcut_;
    Shortcut keys_;
    std::function<void()> on_click_;
};

class CheckItem : public Entry {
public:
    CheckItem(std::string label, std::string shortcut, bool& value)
        : label_(std::move(label)), shortcut_(std::move(shortcut)), keys_(parseShortcut(shortcut_)), value_(value), shown_(value) {}

    Node* findShortcut(const Event& e) override { return isEnabled() && keys_.matches(e) ? this : nullptr; }

    void measure(const TextStyle& style) override { measureRow(style, label_, shortcut_); }

    void paint(DrawList& list, const TextStyle& style) const override {
        paintRow(list, style, label_, shortcut_);
        if (value_) list.rect(rect.x + kTextPadX, rect.y + (rect.height - kMarkSize) / 2, kMarkSize, kMarkSize, disabled ? kDisabled : kAccent);
    }

    bool clickable() const override { return true; }

    void click() override { value_ = !value_; }

    bool changed() const override { return value_ != shown_; }

    void synced() override { shown_ = value_; }

private:
    std::string label_;
    std::string shortcut_;
    Shortcut keys_;
    bool& value_;
    bool shown_;
};

class ItemList : public Entry {
public:
    ItemList(std::vector<std::string>& list, std::function<void(const std::string&)> on_click) : list_(list), on_click_(std::move(on_click)) {}

    void rebuild() {
        children.clear();
        for (const std::string& text : list_)
            children.push_back(std::make_unique<Item>(text, std::string(), [run = on_click_, text] {
                if (run) run(text);
            }));
    }

    void measure(const TextStyle& style) override {
        rect.width = 0;
        rect.height = 0;
        for (const NodePtr& child : children) {
            static_cast<Entry&>(*child).indent = indent;
            child->measure(style);
            rect.width = std::max(rect.width, child->rect.width);
            rect.height += child->rect.height;
        }
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        for (const NodePtr& child : children) {
            child->place(x, y);
            y += child->rect.height;
        }
    }

    void setWidth(float width) override {
        rect.width = width;
        for (const NodePtr& child : children) child->rect.width = width;
    }

private:
    std::vector<std::string>& list_;
    std::function<void(const std::string&)> on_click_;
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

class Menu : public Entry {
public:
    explicit Menu(std::string title) : title_(std::move(title)) {}

    void measure(const TextStyle& style) override {
        bool has_check = false;
        for (const NodePtr& child : children) has_check = has_check || dynamic_cast<CheckItem*>(child.get());
        for (const NodePtr& child : children) {
            if (auto* entry = dynamic_cast<Entry*>(child.get())) entry->indent = has_check ? kCheckIndent : 0;
            if (auto* sub = dynamic_cast<Menu*>(child.get())) sub->nested_ = true;
        }
        Node::measure(style);
        if (nested_) {
            measureRow(style, title_, ">");
        } else if (hasFont(style)) {
            rect.width = textWidth(style, title_) + 2 * kTextPadX;
            rect.height = textHeight(style) + 2 * kTextPadY;
        } else {
            rect.width = kTitleWidth;
            rect.height = kWidgetHeight;
        }
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (nested_) {
            paintRow(list, style, title_, ">");
            return;
        }
        if (!disabled && (pressed || open || hovered))
            list.rect(rect.x, rect.y, rect.width, rect.height, pressed ? kPressed : open ? kIdle : kHover);
        if (hasFont(style) && !title_.empty()) {
            float tw = textWidth(style, title_);
            list.text(*style.font, rect.x + (rect.width - tw) / 2, rect.y + kTextPadY, title_, style.size, disabled ? kDisabled : kText);
        }
    }

    Node* hit(float x, float y) override { return isEnabled() && rect.contains(x, y) ? this : nullptr; }

    bool clickable() const override { return true; }

    bool changed() const override { return open && Node::changed(); }

    bool opensPopup() const override { return true; }

    void openPopup() override {
        for (const NodePtr& child : children)
            if (auto* list = dynamic_cast<ItemList*>(child.get())) list->rebuild();
        open = true;
    }

    bool openEntry(Node* target) override {
        for (const NodePtr& child : children) {
            if (child->openEntry(target)) return true;
            if (!owns(*child, target)) continue;
            for (const NodePtr& other : children)
                if (other.get() != target) other->closePopups();
            if (target->opensPopup()) {
                if (!target->open) target->openPopup();
                for (const NodePtr& inner : target->children) inner->closePopups();
            }
            return true;
        }
        return false;
    }

    const Rect* openSibling(const Node* target) const override {
        for (const NodePtr& child : children)
            if (const Rect* found = child->openSibling(target)) return found;
        for (const NodePtr& child : children) {
            if (!owns(*child, target)) continue;
            for (const NodePtr& other : children)
                if (auto* sub = dynamic_cast<const Menu*>(other.get()); sub && sub->open && other.get() != target) return &sub->panel_;
        }
        return nullptr;
    }

    void layoutOverlay(const TextStyle& style, const Size& viewport) override {
        float width = nested_ ? kTitleWidth : rect.width;
        float height = 2 * kPanelPad;
        for (const NodePtr& entry : children) {
            width = std::max(width, entry->rect.width);
            height += entry->rect.height;
        }
        float view_width = static_cast<float>(viewport.width);
        float view_height = static_cast<float>(viewport.height);
        float x = rect.x;
        float y = rect.y + rect.height;
        if (nested_) {
            x = rect.x + rect.width;
            y = rect.y - kPanelPad;
            bool fits = x + width <= view_width;
            if (!fits && rect.x - width >= 0) {
                x = rect.x - width;
                fits = true;
            }
            if (!fits) {
                y = rect.y + rect.height;
                if (y + height > view_height && rect.y - height >= 0) y = rect.y - height;
            }
            if (y + height > view_height) y = std::max(0.f, view_height - height);
        }
        if (x + width > view_width) x = std::max(0.f, view_width - width);
        panel_ = Rect{x, y, width, height};
        float cy = y + kPanelPad;
        for (const NodePtr& entry : children) {
            entry->place(x, cy);
            if (auto* e = dynamic_cast<Entry*>(entry.get()))
                e->setWidth(width);
            else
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
        if (Node::overlayContains(x, y)) return Node::hitOverlay(x, y);
        for (auto it = children.rbegin(); it != children.rend(); ++it)
            if (Node* found = (*it)->hit(x, y)) return found;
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
    bool nested_ = false;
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

void Node::updateEnabled(bool parent_enabled) {
    shown_enabled = isEnabled();
    disabled = !parent_enabled || !shown_enabled;
    for (const NodePtr& child : children) child->updateEnabled(!disabled);
}

bool Node::needsPaint() const { return shown_enabled != isEnabled() || changed(); }

const char* Node::type() const { return ""; }

bool Node::checked() const { return false; }

bool Node::stretches() const { return false; }

bool Node::shrinks(bool) const { return false; }

Edges Node::defaultPadding() const { return Edges{}; }

float Node::heightFor(float) { return natural_height; }

float Node::resolve(const Length& length, float parent, float fallback) const {
    switch (length.unit) {
        case Length::Unit::Px: return length.value;
        case Length::Unit::Em: return length.value * font_size;
        case Length::Unit::Percent: return parent >= 0 ? parent * length.value / 100 : fallback;
        default: return fallback;
    }
}

Edges Node::padding() const {
    Edges d = defaultPadding();
    return Edges{resolve(layout.padding[0], -1, d.top), resolve(layout.padding[1], -1, d.right), resolve(layout.padding[2], -1, d.bottom),
                 resolve(layout.padding[3], -1, d.left)};
}

bool Node::focusable() const { return false; }

Rect Node::caret() const { return Rect{}; }

void Node::press(float, float, int, bool) {}

void Node::drag(float, float) {}

bool Node::wheel(float x, float y, float amount) {
    for (const NodePtr& child : children)
        if (!child->layout.hidden && child->wheel(x, y, amount)) return true;
    return false;
}

bool Node::reveal(const Node* target) {
    for (const NodePtr& child : children)
        if (child->reveal(target)) return true;
    return false;
}

void Node::selectAll() {}

void Node::insertText(const std::string&) {}

void Node::compose(const std::string&) {}

bool Node::commit() { return false; }

bool Node::key(const Event&, Window&) { return false; }

bool Node::opensPopup() const { return false; }

void Node::openPopup() {}

const Rect* Node::openSibling(const Node* target) const {
    for (const NodePtr& child : children)
        if (const Rect* found = child->openSibling(target)) return found;
    return nullptr;
}

Node* Node::findShortcut(const Event& e) {
    if (!isEnabled()) return nullptr;
    for (const NodePtr& child : children)
        if (Node* found = child->findShortcut(e)) return found;
    return nullptr;
}

bool Node::openEntry(Node* target) {
    for (const NodePtr& child : children)
        if (child->openEntry(target)) return true;
    return false;
}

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
    font_size = static_cast<float>(style.size);
    for (const NodePtr& child : children) {
        child->font_size = font_size;
        child->measure(style);
        child->natural_width = child->rect.width;
        child->natural_height = child->rect.height;
    }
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
        if (child->layout.hidden ? child->shown_enabled != child->isEnabled() : child->needsPaint()) return true;
    return false;
}

void Node::synced() {
    for (const NodePtr& child : children) child->synced();
}

Node* Node::hit(float x, float y) {
    if (!isEnabled() || layout.hidden) return nullptr;
    for (auto it = children.rbegin(); it != children.rend(); ++it)
        if (Node* found = (*it)->hit(x, y)) return found;
    return clickable() && rect.contains(x, y) ? this : nullptr;
}

NodePtr makeColumn() { return std::make_unique<Box>("column", false); }

NodePtr makeRow() { return std::make_unique<Box>("row", true); }

void addChild(Node& parent, NodePtr child) {
    if (child) parent.children.push_back(std::move(child));
}

NodePtr button(std::string label, std::function<void()> on_click) { return std::make_unique<Button>(std::move(label), std::move(on_click)); }

NodePtr checkbox(std::string label, bool& value) { return std::make_unique<Checkbox>(std::move(label), value); }

NodePtr makeMenuBar() { return std::make_unique<MenuBar>(); }

NodePtr makeMenu(std::string title) { return std::make_unique<Menu>(std::move(title)); }

NodePtr separator() { return std::make_unique<Separator>(); }

NodePtr item(std::string label, std::string shortcut, std::function<void()> on_click) {
    return std::make_unique<Item>(std::move(label), std::move(shortcut), std::move(on_click));
}

NodePtr item(std::string label, std::function<void()> on_click) { return std::make_unique<Item>(std::move(label), std::string(), std::move(on_click)); }

NodePtr makeLabel(std::vector<LabelPart> parts) { return std::make_unique<Label>(std::move(parts)); }

std::string formatNumber(double value) {
    std::string text = std::to_string(value);
    std::size_t point = text.find_first_of(".,");
    if (point == std::string::npos) return text;
    std::size_t last = text.find_last_not_of('0');
    text.erase(last == point ? point : last + 1);
    return text == "-0" ? "0" : text;
}

NodePtr scroll(float height, NodePtr content) { return std::make_unique<Scroll>(height, std::move(content)); }

NodePtr check(std::string label, bool& value) { return std::make_unique<CheckItem>(std::move(label), std::string(), value); }

NodePtr check(std::string label, std::string shortcut, bool& value) {
    return std::make_unique<CheckItem>(std::move(label), std::move(shortcut), value);
}

NodePtr items(std::vector<std::string>& list, std::function<void(const std::string&)> on_click) {
    return std::make_unique<ItemList>(list, std::move(on_click));
}

NodePtr enabled(bool& flag, NodePtr widget) {
    if (widget) widget->enabled_flag = &flag;
    return widget;
}

NodePtr style(const std::string& names, NodePtr widget) {
    if (!widget) return widget;
    std::string name;
    for (char c : names + " ") {
        if (c != ' ') {
            name += c;
        } else if (!name.empty()) {
            widget->names.push_back(name[0] == '.' ? name.substr(1) : name);
            name.clear();
        }
    }
    return widget;
}

Ui::Ui(Window& window, Renderer& renderer) : window_(window), renderer_(renderer), root_(std::make_unique<Page>(std::make_unique<Root>())), sheet_(std::make_unique<StyleSheet>()) {
    window_.stopTextInput();
}

Ui::~Ui() = default;

void Ui::setFont(const Font& font, int size) {
    style_.font = &font;
    style_.size = size;
    layout();
    dirty_ = true;
}

void Ui::add(NodePtr node) {
    addChild(*root_->children.front(), std::move(node));
    layout();
    dirty_ = true;
}

void Ui::setMenuBar(NodePtr bar) {
    setHover(nullptr);
    pressed_ = nullptr;
    aiming_ = false;
    bar_ = std::move(bar);
    layout();
    dirty_ = true;
}

bool Ui::setStyle(const std::string& css) {
    sheet_->parse(css);
    style_error_ = sheet_->errors();
    layout();
    dirty_ = true;
    return style_error_.empty();
}

bool Ui::loadStyle(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        style_error_ = "cannot open the style file: " + path;
        return false;
    }
    return setStyle(std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()));
}

const std::string& Ui::styleError() const { return style_error_; }

void Ui::layout() {
    float top = 0;
    Size view = window_.size();
    if (bar_) {
        bar_->updateEnabled(true);
        bar_->measure(style_);
        bar_->place(0, 0);
        bar_->rect.width = static_cast<float>(view.width);
        top = bar_->rect.height;
        bar_->layoutOverlay(style_, view);
    }
    root_->updateEnabled(true);
    auto& page = static_cast<Page&>(*root_);
    sheet_->apply(*root_->children.front());
    page.setView(static_cast<float>(view.width), static_cast<float>(view.height) - top);
    page.measure(style_);
    page.place(0, top);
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
        if (from_overlay) return;
        bool was_open = node->open;
        if (bar_) bar_->closePopups();
        if (!was_open) open(node, false);
    } else {
        node->click();
        if (from_overlay && bar_) bar_->closePopups();
    }
}

void Ui::open(Node* node, bool from_overlay) {
    bool opening = node->opensPopup() && !node->open;
    if (opening && pressed_) {
        pressed_->pressed = false;
        pressed_ = nullptr;
    }
    if (from_overlay)
        bar_->openEntry(node);
    else
        node->openPopup();
    if (opening) layout();
    dirty_ = true;
}

void Ui::setHover(Node* node) {
    if (node == hovered_) return;
    if (hovered_) hovered_->hovered = false;
    hovered_ = node;
    if (node) node->hovered = true;
    dirty_ = true;
}

void Ui::setFocus(Node* node) {
    if (focused_ && focused_->commit()) window_.clearComposition();
    if (node == focused_) return;
    if (focused_) focused_->focused = false;
    if (node && !focused_) window_.startTextInput();
    if (!node) window_.stopTextInput();
    focused_ = node;
    if (node) node->focused = true;
    dirty_ = true;
}

void Ui::dropLostFocus() {
    if (focused_ && !reachable(*root_, focused_)) setFocus(nullptr);
}

bool Ui::focusNext(bool backwards) {
    std::vector<Node*> nodes;
    collectFocusable(*root_, nodes);
    if (nodes.empty()) return false;
    std::size_t count = nodes.size();
    std::size_t at = static_cast<std::size_t>(std::find(nodes.begin(), nodes.end(), focused_) - nodes.begin());
    std::size_t next = 0;
    if (at == count)
        next = backwards ? count - 1 : 0;
    else
        next = backwards ? (at + count - 1) % count : (at + 1) % count;
    setFocus(nodes[next]);
    nodes[next]->selectAll();
    revealFocus();
    return true;
}

void Ui::revealFocus() {
    if (!focused_) return;
    layout();
    for (int i = 0; i < 16 && root_->reveal(focused_); ++i) layout();
}

bool Ui::popupOpen() const { return bar_ && bar_->hasOpenPopup(); }

bool Ui::headsForSubmenu(float x, float y) {
    Node* node = bar_ ? bar_->hitOverlay(x, y) : nullptr;
    const Rect* panel = node ? bar_->openSibling(node) : nullptr;
    if (!panel) return false;
    float edge = 0;
    if (mouse_x_ < panel->x)
        edge = panel->x;
    else if (mouse_x_ >= panel->x + panel->width)
        edge = panel->x + panel->width;
    else
        return false;
    float t = (x - mouse_x_) / (edge - mouse_x_);
    if (t <= 0 || t > 1) return false;
    float top = mouse_y_ + (panel->y - mouse_y_) * t;
    float bottom = mouse_y_ + (panel->y + panel->height - mouse_y_) * t;
    return y >= top && y <= bottom;
}

void Ui::hover(float x, float y, bool moved) {
    aiming_ = moved && headsForSubmenu(x, y);
    mouse_x_ = x;
    mouse_y_ = y;
    if (aiming_) {
        setHover(nullptr);
        return;
    }
    Node* before = hovered_;
    setHover(pick(x, y));
    if (!bar_ || !hovered_ || !bar_->hasOpenPopup()) return;
    if (bar_->hitOverlay(x, y) == hovered_) {
        if (hovered_ != before || (hovered_->opensPopup() && !hovered_->open)) open(hovered_, true);
    } else if (moved && hovered_->opensPopup() && !hovered_->open) {
        bar_->closePopups();
        open(hovered_, false);
    }
}

bool Ui::aiming() const { return aiming_; }

void Ui::stopAiming() {
    if (aiming_) hover(mouse_x_, mouse_y_, false);
}

void Ui::handle(const Event& e) {
    dropLostFocus();
    if (e.type == EventType::MouseMove || e.type == EventType::MouseDown || e.type == EventType::MouseUp) hover(e.x, e.y, e.type == EventType::MouseMove);
    if (e.type == EventType::MouseMove && pressed_) pressed_->drag(e.x, e.y);
    switch (e.type) {
        case EventType::Close:
            closed_ = true;
            break;
        case EventType::Resize:
        case EventType::Expose:
            dirty_ = true;
            break;
        case EventType::MouseLeave:
            aiming_ = false;
            setHover(nullptr);
            break;
        case EventType::MouseDown:
            if (focused_ && focused_->commit()) window_.clearComposition();
            if (e.button == MouseButton::Left) {
                if (Node* node = pick(e.x, e.y)) {
                    if (owns(*root_, node)) {
                        if (!dynamic_cast<Scroll*>(node)) setFocus(node->focusable() ? node : nullptr);
                        node->press(e.x, e.y, e.clicks, e.shift);
                    }
                    node->pressed = true;
                    pressed_ = node;
                    dirty_ = true;
                } else if (bar_ && bar_->hasOpenPopup() && !bar_->overlayContains(e.x, e.y)) {
                    bar_->closePopups();
                    dirty_ = true;
                } else if (!popupOpen()) {
                    setFocus(nullptr);
                }
            }
            break;
        case EventType::KeyDown:
            if (e.key == Key::Escape && bar_ && bar_->hasOpenPopup()) {
                bar_->closePopups();
                aiming_ = false;
                dirty_ = true;
            } else if (!popupOpen() && focused_ && focused_->key(e, window_)) {
                revealFocus();
            } else if (e.key == Key::Tab && !e.ctrl && !e.alt && !popupOpen() && focusNext(e.shift)) {
                break;
            } else if (Node* node = bar_ && !e.repeat ? bar_->findShortcut(e) : nullptr) {
                activate(node, true);
                aiming_ = false;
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
        case EventType::MouseWheel:
            if (!popupOpen() && root_->wheel(e.x, e.y, -e.dy * kScrollStep)) {
                layout();
                if (!pressed_) hover(e.x, e.y, false);
            }
            break;
        case EventType::Text:
            if (focused_ && !popupOpen()) {
                focused_->insertText(e.text);
                revealFocus();
            }
            break;
        case EventType::Compose:
            if (focused_ && !popupOpen()) focused_->compose(e.text);
            break;
        default:
            break;
    }
}

bool Ui::needsRedraw() const { return dirty_ || root_->needsPaint() || (bar_ && bar_->needsPaint()); }

void Ui::paint() {
    dropLostFocus();
    layout();
    if (focused_) {
        Rect c = focused_->caret();
        if (c.x != text_area_.x || c.y != text_area_.y || c.height != text_area_.height) {
            text_area_ = c;
            window_.setTextArea(c.x, c.y, c.width, c.height);
        }
    }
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

void Ui::close() { closed_ = true; }

const DrawList& Ui::drawList() const { return list_; }

void Ui::run() {
    paint();
    Event e;
    while (!closed_) {
        bool was_aiming = aiming_;
        if (was_aiming ? window_.waitEvent(e, kAimDelayMs) : window_.waitEvent(e)) {
            handle(e);
            while (!closed_ && window_.pollEvent(e)) handle(e);
        } else if (was_aiming) {
            stopAiming();
        } else {
            break;
        }
        if (!closed_ && needsRedraw()) paint();
    }
}

}  // namespace cx::gui
