#include "cx/gui/ui.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <mutex>
#include <stdexcept>
#include <map>

#include "box.hpp"
#include "css.hpp"
#include "file.hpp"
#include "icon.hpp"
#include "image.hpp"
#include "motion.hpp"
#include "part.hpp"
#include "style.hpp"
#include "text.hpp"

namespace cx::gui {

using namespace detail;

namespace {

bool loose_plus = false;
bool press_ctrl = false;
std::function<void(const std::vector<std::string>&)> drag_out_hook;
bool show_mnemonics = false;

Key parseMnemonic(std::string& label, int& at) {
    std::string out;
    Key key = Key::None;
    at = -1;
    for (std::size_t i = 0; i < label.size(); ++i) {
        if (label[i] != '&' || i + 1 >= label.size() || label[i + 1] == ' ') {
            out += label[i];
            continue;
        }
        if (label[i + 1] == '&') {
            out += '&';
            ++i;
            continue;
        }
        if (at < 0) {
            at = static_cast<int>(out.size());
            char c = static_cast<char>(std::tolower(static_cast<unsigned char>(label[i + 1])));
            if (c >= 'a' && c <= 'z') key = static_cast<Key>(static_cast<int>(Key::A) + (c - 'a'));
            if (c >= '0' && c <= '9') key = static_cast<Key>(static_cast<int>(Key::Num0) + (c - '0'));
        }
    }
    label = std::move(out);
    return key;
}

struct Shortcut {
    Key key = Key::None;
    bool ctrl = false;
    bool shift = false;
    bool alt = false;

    bool matches(const Event& e) const {
        if (key == Key::None || e.ctrl != ctrl || e.alt != alt) return false;
        if (key == Key::Plus) return (e.key == Key::Plus || e.key == Key::Equal) && (e.shift == shift || (loose_plus && !shift));
        return e.key == key && e.shift == shift;
    }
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
        {".", Key::Period},       {"/", Key::Slash},           {"+", Key::Plus},      {"plus", Key::Plus},   {"minus", Key::Minus},
    };
    for (const auto& [text, key] : names)
        if (name == text) return key;
    return Key::None;
}

std::string keyText(const Event& e) {
    std::string name;
    int k = static_cast<int>(e.key);
    if (e.key >= Key::A && e.key <= Key::Z)
        name = std::string(1, static_cast<char>('A' + k - static_cast<int>(Key::A)));
    else if (e.key >= Key::Num0 && e.key <= Key::Num9)
        name = std::string(1, static_cast<char>('0' + k - static_cast<int>(Key::Num0)));
    else if (e.key >= Key::F1 && e.key <= Key::F12)
        name = "F" + std::to_string(k - static_cast<int>(Key::F1) + 1);
    else {
        static const std::pair<Key, const char*> names[] = {
            {Key::Escape, "Esc"}, {Key::Enter, "Enter"}, {Key::Tab, "Tab"},     {Key::Backspace, "Backspace"}, {Key::Delete, "Del"},
            {Key::Left, "Left"},  {Key::Right, "Right"}, {Key::Up, "Up"},       {Key::Down, "Down"},           {Key::Home, "Home"},
            {Key::End, "End"},    {Key::PageUp, "PageUp"}, {Key::PageDown, "PageDown"}, {Key::Insert, "Insert"}, {Key::Space, "Space"},
            {Key::Minus, "Minus"}, {Key::Equal, "="},    {Key::Comma, ","},     {Key::Period, "."},            {Key::Slash, "/"},
            {Key::Plus, "Plus"},
        };
        for (const auto& [key, text] : names)
            if (key == e.key) name = text;
    }
    if (name.empty()) return name;
    return std::string(e.ctrl ? "Ctrl+" : "") + (e.shift ? "Shift+" : "") + (e.alt ? "Alt+" : "") + name;
}

Shortcut parseShortcut(std::string text) {
    text.erase(std::remove(text.begin(), text.end(), ' '), text.end());
    Shortcut s;
    std::string part;
    if (text.size() >= 2 && text.back() == '+' && text[text.size() - 2] == '+') {
        Shortcut mods = text.size() == 2 ? Shortcut{} : parseShortcut(text.substr(0, text.size() - 2) + "+a");
        if (text.size() > 2 && mods.key == Key::None) return Shortcut{};
        mods.key = Key::Plus;
        return mods;
    }
    if (text == "+") {
        s.key = Key::Plus;
        return s;
    }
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
    for (const Node* part : node.parts)
        if (part == target) return true;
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

bool tabStop(const Node& node, bool bar) {
    std::string_view kind = node.type();
    return node.focusable() && !(bar && (kind == "button" || kind == "checkbox" || kind == "radio" || kind == "toggle"));
}

void collectFocusable(Node& node, std::vector<Node*>& out, bool bar) {
    if (!node.isEnabled() || node.layout.hidden) return;
    if (tabStop(node, bar) && !(std::string_view(node.type()) == "tabbutton" && !node.checked())) out.push_back(&node);
    if (std::string_view(node.alias()) == "radioitem") return;
    for (const NodePtr& child : node.children) collectFocusable(*child, out, bar);
}

float textTop(const Node& node, const TextStyle& style) {
    Edges pad = node.padding();
    return node.rect.y + pad.top + (node.rect.height - pad.top - pad.bottom - textHeight(style)) / 2;
}

void drawMnemonic(DrawList& list, const TextStyle& style, float x, float top, const std::string& label, int at, Color color) {
    if (!show_mnemonics || at < 0 || at >= static_cast<int>(label.size()) || !hasFont(style)) return;
    std::size_t length = 1;
    unsigned char lead = static_cast<unsigned char>(label[static_cast<std::size_t>(at)]);
    if (lead >= 0xF0) length = 4;
    else if (lead >= 0xE0) length = 3;
    else if (lead >= 0xC0) length = 2;
    float before = textWidth(style, label.substr(0, static_cast<std::size_t>(at)));
    float width = textWidth(style, label.substr(static_cast<std::size_t>(at), length));
    float thick = std::max(1.f, std::round(static_cast<float>(style.size) / 14));
    list.rect(std::round(x + before), std::round(top + textHeight(style) * 0.86f), std::max(1.f, std::round(width)), thick, color);
}

float iconWidth(const Node* icon) { return icon && !icon->layout.hidden ? icon->rect.width : 0; }

float iconHeight(const Node* icon) { return icon && !icon->layout.hidden ? icon->rect.height : 0; }

void measureIconText(Node& owner, Node* icon, const TextStyle& style, const std::string& text) {
    if (icon) icon->prepare(style);
    float iw = iconWidth(icon);
    if (!hasFont(style) && iw == 0) {
        owner.rect.width = kWidgetWidth;
        owner.rect.height = kWidgetHeight;
        return;
    }
    Edges pad = owner.padding();
    float tw = hasFont(style) && !text.empty() ? textWidth(style, text) : 0;
    float th = hasFont(style) ? textHeight(style) : 0;
    owner.rect.width = iw + (iw > 0 && tw > 0 ? iconGap(owner) : 0) + tw + pad.left + pad.right;
    owner.rect.height = std::max(th, iconHeight(icon)) + pad.top + pad.bottom;
}

void paintIconText(const Node& owner, Node* icon, DrawList& list, const TextStyle& style, const std::string& text, float reserve = 0) {
    Edges pad = owner.padding();
    float iw = iconWidth(icon);
    float tw = hasFont(style) && !text.empty() ? textWidth(style, text) : 0;
    float gap = iw > 0 && tw > 0 ? iconGap(owner) : 0;
    float left = owner.rect.x + pad.left + (owner.rect.width - pad.left - pad.right - reserve - iw - gap - tw) * alignFactor(owner.look.align.value_or(TextAlign::Center));
    if (iw > 0) {
        icon->rect.x = std::round(left);
        icon->rect.y = std::round(owner.rect.y + pad.top + (owner.rect.height - pad.top - pad.bottom - icon->rect.height) / 2);
        icon->draw(list, style);
    }
    if (tw > 0) drawText(list, style, left + iw + gap, textTop(owner, style), text, textColor(style, owner.disabled));
}

void swapPart(std::vector<Node*>& parts, Node* old, Node* now) {
    parts.erase(std::remove(parts.begin(), parts.end(), old), parts.end());
    if (now) parts.push_back(now);
}

Color shaded(const Node& node, Color c) {
    if (!node.shades() || node.look.background_state || node.disabled || c.a == 0) return c;
    return node.pressed ? pressShade(c) : node.hovered || node.open ? hoverShade(c) : c;
}

std::optional<Color> surfaceOf(const std::optional<Color>& color, const GradientPtr& gradient) {
    if (gradient) return gradient->stops.front().color;
    return color && color->a > 0 ? color : std::nullopt;
}

class Button : public Node {
public:
    Button(NodePtr icon, std::vector<LabelPart> words, std::function<void()> on_click) : parts_(std::move(words)), on_click_(std::move(on_click)), shown_(text()) { setIcon(std::move(icon)); }

    void setIcon(NodePtr icon) override {
        swapPart(parts, icon_.get(), icon.get());
        icon_ = std::move(icon);
    }

    void measure(const TextStyle& style) override {
        text_ = text();
        measureIconText(*this, icon_.get(), style, text_);
    }

    const char* type() const override { return "button"; }

    bool shades() const override { return true; }

    std::optional<Color> background(const TextStyle&) const override {
        if (!look.background) return disabled ? kIdle : pressed ? kPressed : hovered ? kHover : kIdle;
        return shaded(*this, *look.background);
    }

    Edges defaultPadding() const override { return Edges{kTextPadY, kTextPadX, kTextPadY, kTextPadX}; }

    Color defaultBorderColor(const TextStyle& style) const override { return focused && !disabled ? kAccent : Node::defaultBorderColor(style); }

    void paint(DrawList& list, const TextStyle& style) const override { paintIconText(*this, icon_.get(), list, style, text_); }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    bool key(const Event& e, Window&) override {
        if (disabled || e.ctrl || e.alt || (e.key != Key::Space && e.key != Key::Enter)) return false;
        if (!e.repeat) click();
        return true;
    }

    void click() override {
        if (on_click_) on_click_();
    }

    bool changed() const override { return text() != shown_; }

    void synced() override { shown_ = text(); }

private:
    std::string text() const {
        std::string line;
        for (const LabelPart& part : parts_) line += part();
        return line;
    }

    NodePtr icon_;
    std::vector<LabelPart> parts_;
    std::function<void()> on_click_;
    bool addOnClick(std::function<void()> f) override {
        chain(on_click_, std::move(f));
        return true;
    }
    std::string shown_;
    std::string text_;
};

class ImageView : public Node {
public:
    ImageView(std::string path, const std::string* source) : path_(std::move(path)), source_(source) { load(); }

    const char* type() const override { return "image"; }

    bool fitsParent() const override { return true; }

    void measure(const TextStyle&) override {
        if (changed()) {
            path_ = *source_;
            load();
        }
        Edges pad = padding();
        float w = image_ ? static_cast<float>(image_->width) : 0;
        float h = image_ ? static_cast<float>(image_->height) : 0;
        if (image_) {
            float ratio = w / h;
            float side = pad.top + pad.bottom;
            h = std::max(0.f, resolve(layout.height, -1, h + side) - side);
            h = std::min(h, std::max(0.f, resolve(layout.max_height, -1, h + side) - side));
            w = h * ratio;
        }
        rect.width = w + pad.left + pad.right;
        rect.height = h + pad.top + pad.bottom;
    }

    float heightFor(float width) override {
        if (!image_ || width == natural_width) return natural_height;
        Edges pad = padding();
        float w = std::max(0.f, width - pad.left - pad.right);
        return w * static_cast<float>(image_->height) / static_cast<float>(image_->width) + pad.top + pad.bottom;
    }

    void paintBox(DrawList& list, const TextStyle& style) const override {
        std::optional<Color> fill = background(style);
        if (style.animation) fill = glideBackground(*this, fill, *style.animation);
        drawFill(list, rect, fill, gradient(), border(), true);
        drawImage(list);
        drawBorder(list, style, rect, border());
    }

    bool changed() const override { return source_ && *source_ != path_; }

private:
    void drawImage(DrawList& list) const {
        if (!image_) return;
        Edges pad = padding();
        Edges b = border();
        auto under = [](float& side, float width) {
            if (width > 0 && side == width) side -= 1;
        };
        under(pad.top, b.top);
        under(pad.right, b.right);
        under(pad.bottom, b.bottom);
        under(pad.left, b.left);
        Rect in{rect.x + pad.left, rect.y + pad.top, rect.width - pad.left - pad.right, rect.height - pad.top - pad.bottom};
        if (in.width <= 0 || in.height <= 0) return;
        const float inset[4] = {std::max(pad.left, pad.top), std::max(pad.right, pad.top), std::max(pad.right, pad.bottom), std::max(pad.left, pad.bottom)};
        BoxShape shape = shapeOf(rect);
        for (int i = 0; i < 4; ++i) shape.radius[i] = std::max(0.f, shape.radius[i] - inset[i]);
        list.image(in.x, in.y, in.width, in.height, image_, placeImage(*image_, look.object_fit, in.x, in.y, in.width, in.height), shape);
    }

    void load() {
        image_ = nullptr;
        if (path_.empty()) return;
        std::string error;
        image_ = loadImage(path_, error);
        if (!image_) std::fprintf(stderr, "cx::gui: %s\n", error.c_str());
    }

    std::string path_;
    const std::string* source_;
    ImagePtr image_;
};

class Label : public Node {
public:
    explicit Label(std::vector<LabelPart> parts) : parts_(std::move(parts)), shown_(text()) {}

    const char* type() const override { return "label"; }

    Edges defaultPadding() const override { return Edges{kTextPadY, 0, kTextPadY, 0}; }

    bool fitsParent() const override { return style_.wrap || look.ellipsis; }

    void measure(const TextStyle& style) override {
        style_ = style;
        text_ = style.wrap ? text() : joinLines(text());
        lines_.clear();
        if (hasFont(style)) {
            Edges pad = padding();
            float width = 0;
            std::vector<TextLine> lines = splitLines(style, text_);
            for (const TextLine& line : lines) width = std::max(width, line.width);
            rect.width = width + pad.left + pad.right;
            rect.height = lineStep(style) * static_cast<float>(lines.size()) + pad.top + pad.bottom;
        } else {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
        }
    }

    float narrowWidth(bool broken) const override {
        if (!hasFont(style_) || !fitsParent()) return natural_width;
        Edges pad = padding();
        float width = !style_.wrap ? textWidth(style_, "...") : broken ? static_cast<float>(style_.size) : longestWord(style_, text_);
        return width + pad.left + pad.right;
    }

    float heightFor(float width) override {
        if (!hasFont(style_) || width >= natural_width) return natural_height;
        Edges pad = padding();
        return lineStep(style_) * static_cast<float>(linesFor(width).size()) + pad.top + pad.bottom;
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (!hasFont(style) || text_.empty()) return;
        Edges pad = padding();
        const std::vector<TextLine>& lines = linesFor(rect.width);
        float step = lineStep(style);
        float spare = rect.height - pad.top - pad.bottom - step * static_cast<float>(lines.size());
        float y = rect.y + pad.top + (lines.size() > 1 ? std::max(0.f, spare) : spare) / 2 + (step - textHeight(style)) / 2;
        for (const TextLine& line : lines) {
            float room = std::max(0.f, rect.width - pad.left - pad.right - line.width);
            if (!line.text.empty()) drawText(list, style, rect.x + pad.left + room * alignFactor(style.align), y, line.text, textColor(style, disabled));
            y += step;
        }
    }

    bool changed() const override { return text() != shown_; }

    void synced() override { shown_ = text(); }

private:
    std::string text() const {
        std::string line;
        for (const LabelPart& part : parts_) line += part();
        return line;
    }

    const std::vector<TextLine>& linesFor(float width) const {
        if (!lines_.empty() && width == lines_width_) return lines_;
        Edges pad = padding();
        float room = width - pad.left - pad.right;
        if (style_.wrap)
            lines_ = wrapLines(style_, text_, room);
        else
            lines_ = {look.ellipsis ? shortenLine(style_, text_, room) : TextLine{text_, textWidth(style_, text_)}};
        lines_width_ = width;
        return lines_;
    }

    std::vector<LabelPart> parts_;
    std::string shown_;
    std::string text_;
    TextStyle style_;
    mutable std::vector<TextLine> lines_;
    mutable float lines_width_ = 0;
};

class Progress : public Node {
public:
    using Number = std::function<double()>;

    Progress(Number get, Number min, Number max) : get_(std::move(get)), min_(std::move(min)), max_(std::move(max)), track_("track"), fill_("fill") { parts = {&track_, &fill_}; }

    const char* type() const override { return "progress"; }

    float narrowWidth(bool) const override { return 0; }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        for (Node* part : parts) part->prepare(style);
        Edges pad = padding();
        rect.width = kSliderWidth;
        rect.height = pad.top + trackHeight(-1) + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Edges pad = padding();
        Rect in{rect.x + pad.left, rect.y + pad.top, std::max(0.f, rect.width - pad.left - pad.right), std::max(0.f, rect.height - pad.top - pad.bottom)};
        Edges m = track_.margins();
        float width = std::max(0.f, track_.resolve(track_.layout.width, in.width, in.width - m.left - m.right));
        width = std::max(track_.resolve(track_.layout.min_width, in.width, 0), std::min(width, track_.resolve(track_.layout.max_width, in.width, width)));
        float height = track_.layout.height.unit == Length::Unit::Auto ? std::max(0.f, in.height - m.top - m.bottom) : track_.outerHeight(0, in.height);
        track_.at(in.x + m.left, in.y + (in.height - height - m.top - m.bottom) / 2 + m.top, width, height);
        placeFill(track_.inner().width * ratio());
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        track_.draw(list, style);
        if (track_.shown() && fill_.rect.width >= 0.5f) fill_.draw(list, track_.styled(style));
    }

    bool changed() const override { return ratio() != shown_; }

    void synced() override { shown_ = ratio(); }

protected:
    float ratio() const {
        double min = min_();
        double part = (get_() - min) / (max_() - min);
        return part > 0 ? static_cast<float>(std::min(part, 1.0)) : 0.f;
    }

    float trackHeight(float parent) const {
        Edges m = track_.margins();
        float height = track_.layout.height.unit == Length::Unit::Auto ? kSliderHeight : track_.outerHeight(0, parent);
        return track_.shown() ? std::max(0.f, height + m.top + m.bottom) : 0;
    }

    void placeFill(float width) {
        Rect in = track_.inner();
        width = std::clamp(width, 0.f, in.width);
        float height = fill_.layout.height.unit == Length::Unit::Auto ? in.height : std::min(in.height, fill_.outerHeight(0, in.height));
        fill_.at(in.x, in.y + (in.height - height) / 2, width, height);
    }

    Number get_;
    Number min_;
    Number max_;
    Part track_;
    Part fill_;

private:
    float shown_ = -1;
};

class SliderBox : public Progress {
public:
    SliderBox(Number get, std::function<void(double)> set, Number min, Number max, double step, std::function<void()> on_change)
        : Progress(std::move(get), std::move(min), std::move(max)), set_(std::move(set)), step_(step), on_change_(std::move(on_change)), thumb_("thumb", true) {
        parts.push_back(&thumb_);
    }

    const char* type() const override { return "slider"; }

    float narrowWidth(bool) const override { return thumbWidth(); }

    void place(float x, float y) override {
        Progress::place(x, y);
        float size = thumbWidth();
        float height = thumb_.outerHeight(0);
        float left = std::round((track_.rect.width - size) * ratio());
        thumb_.at(track_.rect.x + left, track_.rect.y + (track_.rect.height - height) / 2, size, height);
        placeFill(track_.rect.x + left + size / 2 - track_.inner().x);
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        Progress::paint(list, style);
        thumb_.draw(list, style);
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden) return nullptr;
        const Rect& t = thumb_.rect;
        float top = std::min(rect.y, t.y);
        float bottom = std::max(rect.y + rect.height, t.y + t.height);
        return Rect{rect.x, top, rect.width, bottom - top}.contains(x, y) ? this : nullptr;
    }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    Rect caret() const override { return rect; }

    void press(float x, float, int, bool) override { drag(x, 0); }

    void drag(float x, float) override {
        float size = thumbWidth();
        float room = track_.rect.width - size;
        if (disabled || room <= 0) return;
        change(min_() + (max_() - min_()) * std::clamp((x - track_.rect.x - size / 2) / room, 0.f, 1.f));
    }

    bool key(const Event& e, Window&) override {
        if (disabled || e.ctrl || e.alt) return false;
        double range = max_() - min_();
        double step = range / 20;
        if (std::abs(step) < step_) step = range < 0 ? -step_ : step_;
        double now = min_() + range * ratio();
        switch (e.key) {
            case Key::Left:
            case Key::Down: change(now - step); return true;
            case Key::Right:
            case Key::Up: change(now + step); return true;
            case Key::Home: change(min_()); return true;
            case Key::End: change(max_()); return true;
            default: return false;
        }
    }

private:
    float thumbWidth() const { return thumb_.shown() ? thumb_.outerWidth(0) : 0; }

    void change(double next) {
        double min = min_();
        double max = max_();
        next = std::clamp(next, std::min(min, max), std::max(min, max));
        double before = get_();
        set_(next);
        if (get_() != before && on_change_) on_change_();
    }

    std::function<void(double)> set_;
    double step_;
    std::function<void()> on_change_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    Part thumb_;
};

class Toggle : public Node {
public:
    Toggle(std::string label, const char* mark, const char* box = "box") : box_(box, true), mark_(mark), label_("label", false, Part::Kind::Text) {
        label_.text = std::move(label);
        parts = {&box_, &mark_, &label_};
    }

    bool shades() const override { return true; }

    std::optional<Color> background(const TextStyle&) const override {
        if (!look.background) return std::nullopt;
        return shaded(*this, *look.background);
    }

    Edges defaultPadding() const override { return Edges{kTextPadY, kBoxMargin, kTextPadY, kBoxMargin}; }

    void setIcon(NodePtr icon) override {
        swapPart(parts, icon_.get(), icon.get());
        icon_ = std::move(icon);
    }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        box_.prepare(style);
        mark_.prepare(box_.styled(style));
        label_.prepare(style);
        if (icon_) icon_->prepare(style);
        if (!hasFont(style)) {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
            return;
        }
        Edges pad = padding();
        Rect box = boxSpace();
        Rect text = labelSpace(style);
        float iw = iconWidth(icon_.get());
        float after = iw + (iw > 0 && text.width > 0 ? gap() : 0) + text.width;
        rect.width = pad.left + box.width + (box.width > 0 && after > 0 ? gap() : 0) + after + pad.right;
        rect.height = std::max({pad.top + text.height + pad.bottom, pad.top + iconHeight(icon_.get()) + pad.bottom, box.height});
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Edges pad = padding();
        float top = rect.y + pad.top;
        float height = rect.height - pad.top - pad.bottom;
        float left = rect.x + pad.left;
        Rect box = boxSpace();
        Edges m = box_.margins();
        Rect mark = markSpace();
        box_.at(left + m.left, top + (height - box.height) / 2 + m.top, box_.outerWidth(mark.width), box_.outerHeight(mark.height));
        Rect in = box_.inner();
        Edges mm = mark_.margins();
        mark_.at(in.x + (in.width - mark.width) / 2 + mm.left, in.y + (in.height - mark.height) / 2 + mm.top, mark.width - mm.left - mm.right, mark.height - mm.top - mm.bottom);
        if (box.width > 0) left += box.width + gap();
        if (float iw = iconWidth(icon_.get()); iw > 0) {
            icon_->rect.x = std::round(left);
            icon_->rect.y = std::round(top + (height - icon_->rect.height) / 2);
            left += iw + gap();
        }
        Rect text = labelSpace(last_);
        Edges lm = label_.margins();
        label_.at(left + lm.left, top + (height - text.height) / 2 + lm.top, text.width - lm.left - lm.right, text.height - lm.top - lm.bottom);
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (box_.shown()) {
            box_.draw(list, style);
            mark_.draw(list, box_.styled(style));
        }
        if (iconWidth(icon_.get()) > 0) icon_->draw(list, style);
        if (hasFont(style)) label_.draw(list, style);
    }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    bool key(const Event& e, Window&) override {
        if (disabled || e.ctrl || e.alt || e.key != Key::Space) return false;
        if (!e.repeat) click();
        return true;
    }

protected:
    float gap() const { return std::max(0.f, resolve(layout.column_gap, -1, kBoxGap)); }

    Rect markSpace() const {
        if (!mark_.shown()) return Rect{};
        Edges m = mark_.margins();
        return Rect{0, 0, std::max(0.f, mark_.outerWidth(0) + m.left + m.right), std::max(0.f, mark_.outerHeight(0) + m.top + m.bottom)};
    }

    Rect boxSpace() const {
        if (!box_.shown()) return Rect{};
        Rect mark = markSpace();
        Edges m = box_.margins();
        return Rect{0, 0, std::max(0.f, box_.outerWidth(mark.width) + m.left + m.right), std::max(0.f, box_.outerHeight(mark.height) + m.top + m.bottom)};
    }

    Rect labelSpace(const TextStyle& style) {
        last_ = style;
        if (!label_.shown()) return Rect{};
        Edges m = label_.margins();
        return Rect{0, 0, std::max(0.f, label_.outerWidth(label_.textWidth(style)) + m.left + m.right), std::max(0.f, label_.outerHeight(label_.textHeight(style)) + m.top + m.bottom)};
    }

    Part box_;
    Part mark_;
    Part label_;
    NodePtr icon_;
    TextStyle last_;
};

class Checkbox : public Toggle {
public:
    Checkbox(std::string label, bool& value) : Toggle(std::move(label), "mark"), value_(value), shown_(value) {}

    const char* type() const override { return "checkbox"; }

    bool checked() const override { return value_; }

    void click() override {
        value_ = !value_;
        if (on_change_) on_change_();
    }

    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }

    bool changed() const override { return value_ != shown_; }

    void synced() override { shown_ = value_; }

private:
    bool& value_;
    bool shown_;
    std::function<void()> on_change_;
};

class Switch : public Toggle {
public:
    Switch(std::string label, bool& value, std::function<void()> on_change) : Toggle(std::move(label), "thumb", "track"), value_(value), on_change_(std::move(on_change)), shown_(value) {}

    const char* type() const override { return "toggle"; }

    bool checked() const override { return value_; }

    void click() override {
        value_ = !value_;
        if (on_change_) on_change_();
    }

    bool changed() const override { return value_ != shown_; }

    void synced() override { shown_ = value_; }

    void place(float x, float y) override {
        Toggle::place(x, y);
        Rect in = box_.inner();
        Edges m = mark_.margins();
        float width = mark_.rect.width;
        float left = value_ ? in.x + in.width - m.right - width : in.x + m.left;
        mark_.at(std::round(left), mark_.rect.y, width, mark_.rect.height);
    }

private:
    bool& value_;
    std::function<void()> on_change_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    bool shown_;
};

class Collapse : public Node {
public:
    Collapse(NodePtr icon, std::vector<LabelPart> title, NodePtr content, bool* open)
        : icon_(std::move(icon)), title_parts_(std::move(title)), open_(open ? open : &own_), header_("header", true), arrow_("arrow"), body_("body") {
        if (content) addChild(*this, std::move(content));
        parts = {&header_, &arrow_, &body_};
        if (icon_) parts.push_back(icon_.get());
        shown_open_ = *open_;
        shown_title_ = titleText();
    }

    void setIcon(NodePtr icon) override {
        swapPart(parts, icon_.get(), icon.get());
        icon_ = std::move(icon);
    }

    const char* type() const override { return "collapse"; }

    bool checked() const override { return *open_; }

    bool expanded() const override { return *open_; }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    Rect outlineRect() const override { return header_.rect; }

    void click() override { *open_ = !*open_; }

    bool key(const Event& e, Window&) override {
        if (disabled || e.ctrl || e.alt) return false;
        if (e.key == Key::Space || e.key == Key::Enter) {
            if (!e.repeat) click();
            return true;
        }
        if ((e.key == Key::Right && !*open_) || (e.key == Key::Left && *open_)) {
            click();
            return true;
        }
        return false;
    }

    void measure(const TextStyle& style) override {
        Node* body = content();
        Node::measure(style);
        style_ = style;
        title_ = titleText();
        header_.prepare(style);
        arrow_.prepare(header_.styled(style));
        if (icon_) icon_->prepare(header_.styled(style));
        body_.prepare(style);
        if (body) body->layout.hidden = body->layout.hidden || !*open_;
        Edges pad = padding();
        float head = headerWidth();
        float inside = shownBody() ? bodyWidth(body->resolve(body->layout.width, -1, body->natural_width)) : 0;
        rect.width = std::max(head, inside) + pad.left + pad.right;
        rect.height = heightFor(-1);
    }

    float heightFor(float width) override {
        Edges pad = padding();
        Edges hm = header_.margins();
        float total = header_.shown() ? headerHeight() + hm.top + hm.bottom : 0;
        if (Node* body = shownBody()) {
            float content_w = width < 0 ? body->natural_width : contentWidth(std::max(0.f, width - pad.left - pad.right), *body);
            Edges bm = body_.margins();
            total += body_.outerHeight(width < 0 ? body->natural_height : body->heightFor(content_w)) + bm.top + bm.bottom;
        }
        return total + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Edges pad = padding();
        float inner = std::max(0.f, rect.width - pad.left - pad.right);
        float top = y + pad.top;
        float left = x + pad.left;
        if (header_.shown()) {
            Edges hm = header_.margins();
            float hh = headerHeight();
            header_.at(left + hm.left, top + hm.top, std::max(0.f, inner - hm.left - hm.right), hh);
            Rect in = header_.inner();
            float aw = arrowWidth();
            float ah = arrow_.shown() ? arrow_.outerHeight(0) : 0;
            Edges am = arrow_.margins();
            if (arrow_.shown()) arrow_.at(std::round(in.x + am.left), std::round(in.y + (in.height - ah) / 2), aw - am.left - am.right, ah);
            title_x_ = in.x + aw + (aw > 0 ? headerGap() : 0);
            if (float iw = iconWidth(icon_.get()); iw > 0) {
                icon_->rect.x = std::round(title_x_);
                icon_->rect.y = std::round(in.y + (in.height - icon_->rect.height) / 2);
                title_x_ += iw + (title_.empty() ? 0 : headerGap());
            }
            title_y_ = in.y + (in.height - textHeight(header_.styled(style_))) / 2;
            top += hh + hm.top + hm.bottom;
        }
        Node* body = shownBody();
        if (!body) return;
        Edges bm = body_.margins();
        float bw = std::max(0.f, inner - bm.left - bm.right);
        float cw = contentWidth(inner, *body);
        float ch = body->heightFor(cw);
        float bh = std::max(body_.outerHeight(ch), rect.y + rect.height - pad.bottom - top - bm.top - bm.bottom);
        body_.at(left + bm.left, std::round(top + bm.top), bw, bh);
        Rect in = body_.inner();
        body->rect.width = cw;
        body->rect.height = body->stretches() ? std::max(ch, in.height) : ch;
        body->place(std::round(in.x), std::round(in.y));
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (header_.shown()) {
            header_.draw(list, style);
            TextStyle head = header_.styled(style);
            if (arrow_.shown()) arrow_.draw(list, head);
            if (iconWidth(icon_.get()) > 0) icon_->draw(list, head);
            if (hasFont(head) && !title_.empty()) {
                list.pushClip(header_.rect.x, header_.rect.y, header_.rect.width, header_.rect.height);
                drawText(list, head, title_x_, title_y_, title_, textColor(head, disabled));
                list.popClip();
            }
        }
        if (Node* body = shownBody()) {
            body_.draw(list, style);
            body->draw(list, style);
        }
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden) return nullptr;
        if (header_.shown() && header_.rect.contains(x, y)) return this;
        if (Node* body = shownBody())
            if (Node* found = body->hit(x, y)) return found;
        return nullptr;
    }

    bool changed() const override { return *open_ != shown_open_ || titleText() != shown_title_ || Node::changed(); }

    void synced() override {
        shown_open_ = *open_;
        shown_title_ = titleText();
        Node::synced();
    }

private:
    Node* content() const { return children.empty() ? nullptr : children.front().get(); }

    Node* shownBody() const {
        Node* body = content();
        return body && !body->layout.hidden ? body : nullptr;
    }

    std::string titleText() const {
        std::string line;
        for (const LabelPart& part : title_parts_) line += part();
        return line;
    }

    float headerGap() const { return std::max(0.f, header_.resolve(header_.layout.column_gap, -1, kBoxGap)); }

    float arrowWidth() const {
        if (!arrow_.shown()) return 0;
        Edges am = arrow_.margins();
        return arrow_.outerWidth(0) + am.left + am.right;
    }

    float headerHeight() const {
        TextStyle head = header_.styled(style_);
        Edges am = arrow_.margins();
        float ah = arrow_.shown() ? arrow_.outerHeight(0) + am.top + am.bottom : 0;
        float th = hasFont(head) ? textHeight(head) : kWidgetHeight;
        return header_.outerHeight(std::max({ah, th, iconHeight(icon_.get())}));
    }

    float headerWidth() const {
        if (!header_.shown()) return 0;
        TextStyle head = header_.styled(style_);
        float aw = arrowWidth();
        float tw = hasFont(head) && !title_.empty() ? textWidth(head, title_) : 0;
        float iw = iconWidth(icon_.get());
        float lead = iw + (iw > 0 && tw > 0 ? headerGap() : 0) + tw;
        Edges hm = header_.margins();
        return header_.outerWidth(aw + (aw > 0 && lead > 0 ? headerGap() : 0) + lead) + hm.left + hm.right;
    }

    float bodyWidth(float content) const {
        Edges bm = body_.margins();
        return body_.outerWidth(content) + bm.left + bm.right;
    }

    float contentWidth(float inner, Node& body) const {
        Edges bm = body_.margins();
        Edges bp = body_.padding();
        float room = std::max(0.f, inner - bm.left - bm.right - bp.left - bp.right);
        return body.resolve(body.layout.width, room, body.stretches() ? room : std::min(room, body.natural_width));
    }

    NodePtr icon_;
    std::vector<LabelPart> title_parts_;
    bool own_ = false;
    bool* open_;
    Part header_;
    Part arrow_;
    Part body_;
    TextStyle style_;
    std::string title_;
    float title_x_ = 0;
    float title_y_ = 0;
    bool shown_open_ = false;
    std::string shown_title_;
};

class Splitter;

class SplitHandle : public Part {
public:
    SplitHandle(Splitter& owner) : Part("handle", true), owner_(owner) {}

    bool clickable() const override { return true; }

    Cursor defaultCursor() const override;

    void press(float x, float y, int clicks, bool shift) override;

    void drag(float x, float y) override;

    Node* focusTarget() override;

private:
    Splitter& owner_;
};

class Splitter : public Node {
public:
    Splitter(NodePtr first, NodePtr second, bool vertical, float* ratio) : vertical_(vertical), ratio_(ratio ? ratio : &own_), handle_(*this) {
        children.push_back(first ? std::move(first) : makeColumn());
        children.push_back(second ? std::move(second) : makeColumn());
        parts = {&handle_};
        shown_ = *ratio_;
        shown_collapsed_ = *collapsed_;
    }

    void setPaneMin(float first, float second) override {
        min_[0] = std::max(0.f, first);
        min_[1] = std::max(0.f, second);
    }

    void setCollapsible(Pane pane, bool* collapsed) override {
        pane_ = pane;
        collapsed_ = collapsed ? collapsed : &own_collapsed_;
        shown_collapsed_ = *collapsed_;
    }

    bool collapsed() const override { return folded() != nullptr; }

    void toggle() {
        if (pane_ != Pane::None && !disabled) *collapsed_ = !*collapsed_;
    }

    const char* type() const override { return "splitter"; }

    const char* alias() const override { return vertical_ ? "vsplit" : "hsplit"; }

    bool vertical() const { return vertical_; }

    bool stretches() const override { return true; }

    bool shrinks(bool) const override { return true; }

    bool focusable() const override { return true; }

    Rect outlineRect() const override { return handle_.rect; }

    void syncParts() override { handle_.disabled = disabled; }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        if (Node* hidden = folded()) hidden->layout.hidden = true;
        handle_.prepare(style);
        Edges pad = padding();
        Node& a = *children[0];
        Node& b = *children[1];
        float aw = a.layout.hidden ? 0 : a.natural_width;
        float bw = b.layout.hidden ? 0 : b.natural_width;
        float ah = a.layout.hidden ? 0 : a.natural_height;
        float bh = b.layout.hidden ? 0 : b.natural_height;
        if (vertical_) {
            rect.width = std::max(aw, bw) + pad.left + pad.right;
            rect.height = ah + thickness() + bh + pad.top + pad.bottom;
        } else {
            rect.width = aw + thickness() + bw + pad.left + pad.right;
            rect.height = std::max(ah, bh) + pad.top + pad.bottom;
        }
    }

    float heightFor(float width) override {
        if (width == natural_width) return natural_height;
        Edges pad = padding();
        float inner = std::max(0.f, width - pad.left - pad.right);
        Node& a = *children[0];
        Node& b = *children[1];
        if (vertical_) return a.heightFor(inner) + thickness() + b.heightFor(inner) + pad.top + pad.bottom;
        auto [first, second] = sizes(inner);
        return std::max(a.heightFor(first), b.heightFor(second)) + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Edges pad = padding();
        area_ = Rect{x + pad.left, y + pad.top, std::max(0.f, rect.width - pad.left - pad.right), std::max(0.f, rect.height - pad.top - pad.bottom)};
        Node& a = *children[0];
        Node& b = *children[1];
        float t = thickness();
        auto [first, second] = sizes(vertical_ ? area_.height : area_.width);
        if (vertical_) {
            a.rect.width = b.rect.width = area_.width;
            a.rect.height = first;
            b.rect.height = second;
            a.place(area_.x, area_.y);
            handle_.at(area_.x, area_.y + first, area_.width, t);
            b.place(area_.x, area_.y + first + t);
        } else {
            a.rect.height = b.rect.height = area_.height;
            a.rect.width = first;
            b.rect.width = second;
            a.place(area_.x, area_.y);
            handle_.at(area_.x + first, area_.y, t, area_.height);
            b.place(area_.x + first + t, area_.y);
        }
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        list.pushClip(area_.x, area_.y, area_.width, area_.height);
        Node::paint(list, style);
        list.popClip();
        if (handle_.shown()) handle_.draw(list, style);
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden) return nullptr;
        if (grabArea().contains(x, y)) return &handle_;
        return Node::hit(x, y);
    }

    bool key(const Event& e, Window&) override {
        if (disabled || e.ctrl || e.alt) return false;
        float step = e.shift ? 50 : 10;
        if ((vertical_ ? e.key == Key::Up : e.key == Key::Left)) moveBy(-step);
        else if ((vertical_ ? e.key == Key::Down : e.key == Key::Right)) moveBy(step);
        else if (e.key == Key::Home) moveTo(0);
        else if (e.key == Key::End) moveTo(1e9f);
        else if (e.key == Key::Enter && pane_ != Pane::None) toggle();
        else return false;
        return true;
    }

    void start(float x, float y) {
        dragging_open_ = folded() != nullptr;
        float at = vertical_ ? y - handle_.rect.y : x - handle_.rect.x;
        grab_ = std::clamp(at, 0.f, thickness());
    }

    void dragTo(float x, float y) {
        if (dragging_open_) {
            *collapsed_ = false;
            dragging_open_ = false;
            return;
        }
        if (folded()) return;
        moveTo((vertical_ ? y - area_.y : x - area_.x) - grab_);
    }

    bool changed() const override { return *ratio_ != shown_ || *collapsed_ != shown_collapsed_ || Node::changed(); }

    void synced() override {
        shown_ = *ratio_;
        shown_collapsed_ = *collapsed_;
        Node::synced();
    }

private:
    float thickness() const {
        if (!handle_.shown()) return 0;
        return std::max(0.f, vertical_ ? handle_.outerHeight(0) : handle_.outerWidth(0));
    }

    bool moved_ = false;

    Node* folded() const {
        if (!*collapsed_ || pane_ == Pane::None) return nullptr;
        return children[pane_ == Pane::First ? 0 : 1].get();
    }

    float least(const Node& node) const {
        if (node.layout.hidden) return 0;
        float given = min_[&node == children[0].get() ? 0 : 1];
        if (given >= 0) return given;
        float m = vertical_ ? node.resolve(node.layout.min_height, -1, kPaneMin) : node.resolve(node.layout.min_width, -1, kPaneMin);
        return std::max(0.f, m);
    }

    std::pair<float, float> sizes(float total) const {
        float room = std::max(0.f, total - thickness());
        if (Node* hidden = folded()) return hidden == children[0].get() ? std::pair{0.f, room} : std::pair{room, 0.f};
        float low = least(*children[0]);
        float high = std::max(low, room - least(*children[1]));
        float ratio = std::isfinite(*ratio_) ? std::clamp(*ratio_, 0.f, 1.f) : 0.5f;
        const Length& want = vertical_ ? children[0]->layout.height : children[0]->layout.width;
        if (!moved_ && want.unit != Length::Unit::Auto && room > 0) ratio = std::clamp(children[0]->resolve(want, room, room * ratio) / room, 0.f, 1.f);
        float first = std::round(std::clamp(room * ratio, std::min(low, room), std::min(high, room)));
        return {first, std::max(0.f, room - first)};
    }

    void moveTo(float first) {
        if (folded()) return;
        float total = vertical_ ? area_.height : area_.width;
        float room = std::max(0.f, total - thickness());
        if (room <= 0) return;
        float low = least(*children[0]);
        float high = std::max(low, room - least(*children[1]));
        first = std::clamp(first, std::min(low, room), std::min(high, room));
        *ratio_ = first / room;
        moved_ = true;
    }

    void moveBy(float delta) {
        auto [first, second] = sizes(vertical_ ? area_.height : area_.width);
        (void)second;
        moveTo(first + delta);
    }

    Rect grabArea() const {
        if (!handle_.shown() || handle_.disabled) return Rect{};
        Rect r = handle_.rect;
        float extra = std::max(0.f, (kGrab - (vertical_ ? r.height : r.width)) / 2);
        if (vertical_) return Rect{r.x, r.y - extra, r.width, r.height + extra * 2};
        return Rect{r.x - extra, r.y, r.width + extra * 2, r.height};
    }

    static constexpr float kPaneMin = 24;
    static constexpr float kGrab = 7;

    bool vertical_;
    float own_ = 0.5f;
    float* ratio_;
    float min_[2] = {-1, -1};
    Pane pane_ = Pane::First;
    bool own_collapsed_ = false;
    bool* collapsed_ = &own_collapsed_;
    bool shown_collapsed_ = false;
    bool dragging_open_ = false;
    SplitHandle handle_;
    Rect area_;
    float grab_ = 0;
    float shown_ = 0.5f;
};

Cursor SplitHandle::defaultCursor() const { return owner_.vertical() ? Cursor::ResizeY : Cursor::ResizeX; }

void SplitHandle::press(float x, float y, int clicks, bool) {
    if (clicks == 2) {
        owner_.toggle();
        return;
    }
    owner_.start(x, y);
}

void SplitHandle::drag(float x, float y) {
    if (!disabled) owner_.dragTo(x, y);
}

Node* SplitHandle::focusTarget() { return &owner_; }

class Radio : public Toggle {
public:
    Radio(std::string label, int& value, int number, std::function<void()> on_change)
        : Toggle(std::move(label), "dot"), value_(value), number_(number), on_change_(std::move(on_change)), shown_(value == number) {}

    const char* type() const override { return "radio"; }

    bool checked() const override { return value_ == number_; }

    void click() override {
        if (value_ == number_) return;
        value_ = number_;
        if (on_change_) on_change_();
    }

    bool changed() const override { return checked() != shown_; }

    void synced() override { shown_ = checked(); }

private:
    int& value_;
    int number_;
    std::function<void()> on_change_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    bool shown_;
};

class RadioItem : public Box {
public:
    RadioItem(int& value, int number, NodePtr content, std::function<void()> on_change)
        : Box("radio", false), value_(value), number_(number), on_change_(std::move(on_change)), shown_(value == number) {
        if (content) addChild(*this, std::move(content));
    }

    const char* alias() const override { return "radioitem"; }

    bool checked() const override { return value_ == number_; }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    void click() override {
        if (value_ == number_) return;
        value_ = number_;
        if (on_change_) on_change_();
    }

    bool key(const Event& e, Window&) override {
        if (disabled || e.ctrl || e.alt || e.key != Key::Space) return false;
        if (!e.repeat) click();
        return true;
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden || !rect.contains(x, y)) return nullptr;
        return this;
    }

    bool changed() const override { return checked() != shown_ || Box::changed(); }

    void synced() override {
        shown_ = checked();
        Box::synced();
    }

private:
    int& value_;
    int number_;
    std::function<void()> on_change_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    bool shown_;
};

class Tabs;
class TabButton;

class TabPage : public Box {
public:
    TabPage(NodePtr icon, std::vector<LabelPart> parts, NodePtr content) : Box("tabpage", false), icon_(std::move(icon)), parts_(std::move(parts)) {
        if (content) addChild(*this, std::move(content));
    }

    std::vector<LabelPart> takeParts() { return std::move(parts_); }

    NodePtr takeIcon() { return std::move(icon_); }

    std::function<void()> takeClose() { return std::move(on_close_); }

    bool* dirtyFlag() const { return dirty_; }

    void setIcon(NodePtr icon) override { icon_ = std::move(icon); }

    void setClosable(std::function<void()> on_close) override { on_close_ = std::move(on_close); }

    void setDirty(bool* flag) override { dirty_ = flag; }

private:
    NodePtr icon_;
    std::vector<LabelPart> parts_;
    std::function<void()> on_close_;
    bool* dirty_ = nullptr;
};

class TabClose : public Part {
public:
    explicit TabClose(TabButton& owner) : Part("close"), owner_(owner) {}

    bool clickable() const override { return true; }

    void click() override;

    TabButton& owner() const { return owner_; }

private:
    TabButton& owner_;
};

class TabButton : public Node {
public:
    TabButton(Tabs& owner, int index, NodePtr icon, std::vector<LabelPart> parts, std::function<void()> on_close, bool* dirty)
        : owner_(owner), index_(index), icon_(std::move(icon)), parts_(std::move(parts)), on_close_(std::move(on_close)), dirty_flag_(dirty), close_(*this), dot_("dirty"), shown_(text()) {
        if (icon_) this->parts.push_back(icon_.get());
        if (on_close_) this->parts.push_back(&close_);
        if (dirty_flag_) this->parts.push_back(&dot_);
        shown_dirty_ = isDirty();
    }

    const char* type() const override { return "tabbutton"; }

    bool checked() const override;

    Edges defaultPadding() const override { return Edges{kTextPadY, kTextPadX, kTextPadY, kTextPadX}; }

    void measure(const TextStyle& style) override {
        text_ = text();
        measureIconText(*this, icon_.get(), style, text_);
        if (on_close_) close_.prepare(style);
        if (dirty_flag_) dot_.prepare(style);
        float slot_h = 0;
        slot_ = 0;
        if (on_close_ && close_.shown()) {
            Edges m = close_.margins();
            slot_ = close_.outerWidth(0) + m.left + m.right;
            slot_h = close_.outerHeight(0) + m.top + m.bottom;
        }
        if (dirty_flag_ && dot_.shown()) {
            Edges m = dot_.margins();
            slot_ = std::max(slot_, dot_.outerWidth(0) + m.left + m.right);
            slot_h = std::max(slot_h, dot_.outerHeight(0) + m.top + m.bottom);
        }
        rect.width += slot_;
        Edges pad = padding();
        rect.height = std::max(rect.height, slot_h + pad.top + pad.bottom);
    }

    void place(float x, float y) override {
        Node::place(x, y);
        Edges pad = padding();
        float right = rect.x + rect.width - pad.right;
        float middle = rect.y + pad.top + (rect.height - pad.top - pad.bottom) / 2;
        auto put = [&](Part& part) {
            Edges m = part.margins();
            float w = part.outerWidth(0);
            float h = part.outerHeight(0);
            float left = right - slot_ + (slot_ - w - m.left - m.right) / 2 + m.left;
            part.at(std::round(left), std::round(middle - h / 2), w, h);
        };
        if (on_close_) put(close_);
        if (dirty_flag_) put(dot_);
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        paintIconText(*this, icon_.get(), list, style, text_, slot_);
        if (closeShown())
            close_.draw(list, style);
        else if (isDirty() && dot_.shown())
            dot_.draw(list, style);
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden || !rect.contains(x, y)) return nullptr;
        if (closeShown() && close_.rect.contains(x, y)) return &close_;
        return this;
    }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    void click() override;

    bool key(const Event& e, Window&) override;

    Node* focusTarget() override { return std::exchange(target_, nullptr); }

    bool changed() const override { return text() != shown_ || checked() != shown_checked_ || isDirty() != shown_dirty_; }

    void synced() override {
        shown_ = text();
        shown_checked_ = checked();
        shown_dirty_ = isDirty();
    }

    void syncParts() override {
        close_.disabled = disabled;
        dot_.disabled = disabled;
    }

    bool closable() const { return static_cast<bool>(on_close_); }

    const std::function<void()>& closeAction() const { return on_close_; }

    void requestClose();

private:
    bool isDirty() const { return dirty_flag_ && *dirty_flag_; }

    bool closeShown() const { return on_close_ && close_.shown() && (!isDirty() || !dot_.shown() || hovered || close_.hovered); }

    std::string text() const {
        std::string line;
        for (const LabelPart& part : parts_) line += part();
        return line;
    }

    Tabs& owner_;
    int index_;
    NodePtr icon_;
    std::vector<LabelPart> parts_;
    std::function<void()> on_close_;
    bool* dirty_flag_;
    TabClose close_;
    Part dot_;
    std::string shown_;
    bool shown_checked_ = false;
    bool shown_dirty_ = false;
    std::string text_;
    float slot_ = 0;
    Node* target_ = nullptr;
};

class TabStrip : public Box {
public:
    TabStrip() : Box("tabbar", true) {}

    void place(float x, float y) override {
        float width = rect.width;
        rect.width = std::max(width, natural_width);
        float overflow = std::max(0.f, rect.width - width);
        offset_ = std::clamp(offset_, 0.f, overflow);
        Box::place(x - offset_, y);
        rect.x = x;
        rect.width = width;
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        list.pushClip(rect.x, rect.y, rect.width, rect.height);
        Box::paint(list, style);
        list.popClip();
    }

    Node* hit(float x, float y) override { return rect.contains(x, y) ? Box::hit(x, y) : nullptr; }

    bool wheel(float x, float y, float amount) override {
        if (!rect.contains(x, y) || natural_width <= rect.width) return false;
        float before = offset_;
        offset_ = std::clamp(offset_ + amount, 0.f, natural_width - rect.width);
        return offset_ != before;
    }

    bool reveal(const Node* target) override {
        for (const NodePtr& child : children)
            if (child.get() == target || owns(*child, target)) return show(*child);
        return false;
    }

    bool show(const Node& button) {
        float before = offset_;
        if (button.rect.x < rect.x)
            offset_ -= rect.x - button.rect.x;
        else if (button.rect.x + button.rect.width > rect.x + rect.width)
            offset_ += button.rect.x + button.rect.width - rect.x - rect.width;
        offset_ = std::clamp(offset_, 0.f, std::max(0.f, natural_width - rect.width));
        return offset_ != before;
    }

    bool changed() const override { return offset_ != shown_offset_ || Box::changed(); }

    void synced() override {
        shown_offset_ = offset_;
        Box::synced();
    }

private:
    float offset_ = 0;
    float shown_offset_ = 0;
};

enum class TabsMode { Full, BarOnly, PagesOnly };

class Tabs : public Node {
public:
    Tabs(int& value, std::vector<NodePtr> pages, std::function<void()> on_change, TabsMode mode = TabsMode::Full) : value_(value), on_change_(std::move(on_change)), mode_(mode) {
        children.push_back(std::make_unique<TabStrip>());
        bar_ = static_cast<TabStrip*>(children.front().get());
        for (NodePtr& page : pages) addPage(std::move(page));
        shown_ = current();
    }

    Tabs(int& value, TabSource source, std::function<void()> on_change, TabsMode mode = TabsMode::Full) : value_(value), on_change_(std::move(on_change)), source_(std::move(source)), mode_(mode) {
        children.push_back(std::make_unique<TabStrip>());
        bar_ = static_cast<TabStrip*>(children.front().get());
        build();
        shown_ = current();
    }

    const char* type() const override { return mode_ == TabsMode::PagesOnly ? "pages" : "tabs"; }

    bool stretches() const override { return true; }

    int count() const { return static_cast<int>(children.size()) - 1; }

    int current() const { return value_ >= 0 && value_ < count() ? value_ : mode_ == TabsMode::PagesOnly ? -1 : 0; }

    bool selectable(int i) const { return i >= 0 && i < count() && children[static_cast<std::size_t>(i) + 1]->isEnabled(); }

    Node* button(int i) const { return i >= 0 && i < count() ? bar_->children[static_cast<std::size_t>(i)].get() : nullptr; }

    bool barHidden() const { return bar_->layout.hidden; }

    void choose(int i) {
        if (!selectable(i)) return;
        int before = current();
        value_ = i;
        if (before != i && on_change_) on_change_();
    }

    int step(int from, int direction) const {
        for (int k = 1; k <= count(); ++k) {
            int i = ((from + direction * k) % count() + count()) % count();
            if (selectable(i)) return i;
        }
        return -1;
    }

    Node* move(int from, int direction) {
        int i = step(from, direction);
        if (i < 0 || i == from) return nullptr;
        choose(i);
        return button(i);
    }

    bool stale() const { return source_.size && (source_.size() != built_size_ || source_.data() != built_data_); }

    void rebuild() {
        bar_->children.clear();
        children.resize(1);
        build();
        revealed_ = -1;
    }

    void requestClose(int index) {
        if (std::find(pending_.begin(), pending_.end(), index) == pending_.end()) pending_.push_back(index);
    }

    bool hasPending() const { return !pending_.empty(); }

    std::vector<NodePtr> takePages() {
        std::vector<NodePtr> out;
        for (std::size_t i = 1; i < children.size(); ++i) out.push_back(std::move(children[i]));
        children.resize(1);
        bar_->children.clear();
        revealed_ = -1;
        return out;
    }

    void putPages(std::vector<NodePtr> pages) {
        for (NodePtr& page : pages) addPage(std::move(page));
    }

    void runPending() {
        std::vector<int> list = std::move(pending_);
        pending_.clear();
        if (list.empty() || list.front() < 0 || list.front() >= count()) return;
        int index = list.front();
        std::function<void()> action = static_cast<TabButton*>(button(index))->closeAction();
        if (!action) return;
        std::size_t before = source_.size ? source_.size() : static_cast<std::size_t>(count());
        int page = current();
        action();
        if (!source_.size || source_.size() + 1 != before) return;
        int after = static_cast<int>(before) - 1;
        if (page > index)
            value_ = page - 1;
        else if (page == index)
            value_ = std::max(0, std::min(index, after - 1));
        if (on_closed_) on_closed_(index);
        if (page == index && after > 0 && on_change_) on_change_();
    }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        int shown = current();
        bool bar_only = mode_ == TabsMode::BarOnly;
        if (mode_ == TabsMode::PagesOnly) bar_->layout.hidden = true;
        hidden_.assign(static_cast<std::size_t>(count()), false);
        Edges pad = padding();
        float width = bar_->layout.hidden ? 0 : bar_->natural_width;
        page_height_ = 0;
        for (int i = 0; i < count(); ++i) {
            Node& page = *children[static_cast<std::size_t>(i) + 1];
            hidden_[static_cast<std::size_t>(i)] = page.layout.hidden || bar_only;
            if (!hidden_[static_cast<std::size_t>(i)]) {
                width = std::max(width, page.natural_width);
                page_height_ = std::max(page_height_, page.natural_height);
            }
            page.layout.hidden = page.layout.hidden || i != shown || bar_only;
        }
        float bar = bar_->layout.hidden ? 0 : bar_->natural_height + (bar_only ? 0 : gap());
        rect.width = width + pad.left + pad.right;
        rect.height = bar + (bar_only ? 0 : page_height_) + pad.top + pad.bottom;
    }

    float narrowWidth(bool broken) const override {
        float width = 0;
        for (int i = 0; i < count(); ++i)
            if (!hidden_.empty() && !hidden_[static_cast<std::size_t>(i)]) width = std::max(width, broken ? children[static_cast<std::size_t>(i) + 1]->broken_width : children[static_cast<std::size_t>(i) + 1]->narrow_width);
        Edges pad = padding();
        return width + pad.left + pad.right;
    }

    float heightFor(float width) override {
        if (width == natural_width) return natural_height;
        Edges pad = padding();
        float inner = std::max(0.f, width - pad.left - pad.right);
        float tallest = 0;
        for (int i = 0; i < count(); ++i)
            if (!hidden_[static_cast<std::size_t>(i)]) tallest = std::max(tallest, children[static_cast<std::size_t>(i) + 1]->heightFor(inner));
        if (mode_ == TabsMode::BarOnly) return (bar_->layout.hidden ? 0 : bar_->natural_height) + pad.top + pad.bottom;
        return (bar_->layout.hidden ? 0 : bar_->natural_height + gap()) + tallest + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Edges pad = padding();
        float inner = std::max(0.f, rect.width - pad.left - pad.right);
        float top = y + pad.top;
        if (!bar_->layout.hidden) {
            bar_->rect.width = inner;
            bar_->rect.height = bar_->natural_height;
            bar_->place(x + pad.left, top);
            if (revealed_ != current() && button(current())) {
                revealed_ = current();
                if (bar_->show(*button(current()))) bar_->place(x + pad.left, top);
            }
            top += bar_->rect.height + gap();
        }
        float height = std::max(0.f, rect.y + rect.height - pad.bottom - top);
        for (int i = 0; i < count(); ++i) {
            Node& page = *children[static_cast<std::size_t>(i) + 1];
            page.rect.width = inner;
            page.rect.height = height;
            page.place(x + pad.left, std::round(top));
        }
    }

    bool changed() const override { return current() != shown_ || Node::changed(); }

    void synced() override {
        shown_ = current();
        Node::synced();
    }

private:
    void hookPage(Node& page) {
        if (page.page_hooked) return;
        page.page_hooked = true;
        Node* at = &page;
        std::function<void(Node&)> walk = [&](Node& node) {
            const Values& v = node.values;
            if (v.text || v.flag || v.index || v.get_number)
                node.addOnChange([this, at] {
                    if (on_page_change_) on_page_change_(pageIndex(at));
                });
            node.addOnZoom([this, at] {
                if (on_page_zoom_) on_page_zoom_(pageIndex(at));
            });
            for (const NodePtr& child : node.children) walk(*child);
        };
        walk(page);
    }

    int pageIndex(const Node* page) const {
        for (std::size_t i = 1; i < children.size(); ++i)
            if (children[i].get() == page) return static_cast<int>(i) - 1;
        return -1;
    }

    void addPage(NodePtr page) {
        if (mode_ == TabsMode::PagesOnly) {
            if (!page) page = std::make_unique<Box>("column", false);
            hookPage(*page);
            auto button = std::make_unique<TabButton>(*this, count(), nullptr, std::vector<LabelPart>{}, nullptr, nullptr);
            addChild(*bar_, std::move(button));
            children.push_back(std::move(page));
            return;
        }
        if (!page) page = std::make_unique<TabPage>(nullptr, std::vector<LabelPart>{}, nullptr);
        if (!dynamic_cast<TabPage*>(page.get())) page = std::make_unique<TabPage>(nullptr, std::vector<LabelPart>{}, std::move(page));
        auto& source = static_cast<TabPage&>(*page);
        NodePtr icon = source.takeIcon();
        auto button = std::make_unique<TabButton>(*this, count(), std::move(icon), source.takeParts(), source.takeClose(), source.dirtyFlag());
        button->enabled_flag = page->enabled_flag;
        button->enabled_when = page->enabled_when;
        addChild(*bar_, std::move(button));
        children.push_back(std::move(page));
    }

    void build() {
        built_size_ = source_.size();
        built_data_ = source_.data();
        for (std::size_t i = 0; i < built_size_; ++i) addPage(source_.make(i));
    }

    float gap() const { return std::max(0.f, resolve(layout.row_gap, -1, 0)); }

    int& value_;
    std::function<void()> on_change_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    bool addOnTabClose(std::function<void(int)> f) override {
        if (!on_closed_) {
            on_closed_ = std::move(f);
        } else {
            on_closed_ = [first = std::move(on_closed_), next = std::move(f)](int i) {
                first(i);
                next(i);
            };
        }
        return true;
    }
    bool addOnPageChange(std::function<void(int)> f) override {
        if (mode_ != TabsMode::PagesOnly) return false;
        if (!on_page_change_) {
            on_page_change_ = std::move(f);
        } else {
            on_page_change_ = [first = std::move(on_page_change_), next = std::move(f)](int i) {
                first(i);
                next(i);
            };
        }
        return true;
    }
    bool addOnPageZoom(std::function<void(int)> f) override {
        if (mode_ != TabsMode::PagesOnly) return false;
        if (!on_page_zoom_) {
            on_page_zoom_ = std::move(f);
        } else {
            on_page_zoom_ = [first = std::move(on_page_zoom_), next = std::move(f)](int i) {
                first(i);
                next(i);
            };
        }
        return true;
    }
    std::function<void(int)> on_closed_;
    std::function<void(int)> on_page_change_;
    std::function<void(int)> on_page_zoom_;
    TabSource source_;
    std::size_t built_size_ = 0;
    const void* built_data_ = nullptr;
    std::vector<int> pending_;
    TabStrip* bar_ = nullptr;
    int shown_ = 0;
    int revealed_ = -1;
    float page_height_ = 0;
    std::vector<bool> hidden_;
    TabsMode mode_ = TabsMode::Full;
};

bool TabButton::checked() const { return owner_.current() == index_; }

void TabButton::click() { owner_.choose(index_); }

void TabButton::requestClose() {
    if (on_close_ && !disabled) owner_.requestClose(index_);
}

void TabClose::click() { owner_.requestClose(); }

bool TabButton::key(const Event& e, Window&) {
    if (disabled || e.ctrl || e.alt) return false;
    if (e.key == Key::Space || e.key == Key::Enter) {
        if (!e.repeat) click();
        return true;
    }
    if (e.key != Key::Left && e.key != Key::Right) return false;
    target_ = owner_.move(index_, e.key == Key::Left ? -1 : 1);
    return true;
}

TabButton* tabButtonOf(Node* node) {
    if (auto* close = dynamic_cast<TabClose*>(node)) return &close->owner();
    return dynamic_cast<TabButton*>(node);
}

void collectAllTabs(Node& node, std::vector<Tabs*>& out) {
    if (auto* tabs = dynamic_cast<Tabs*>(&node)) out.push_back(tabs);
    for (const NodePtr& child : node.children) collectAllTabs(*child, out);
}

void collectTabs(Node& node, std::vector<Tabs*>& out) {
    if (!node.isEnabled() || node.layout.hidden) return;
    if (auto* tabs = dynamic_cast<Tabs*>(&node)) out.push_back(tabs);
    for (const NodePtr& child : node.children) collectTabs(*child, out);
}

class Scroll : public Node {
public:
    Scroll(float height, NodePtr content) : view_(std::max(0.f, height)) {
        addChild(*this, std::move(content));
        parts = {&bar_.node()};
    }

    const char* type() const override { return "scroll"; }

    bool shrinks(bool vertical) const override { return vertical; }

    bool fitsParent() const override { return broken_width < natural_width; }

    float narrowWidth(bool broken) const override {
        const Node* child = content();
        return child ? natural_width - std::max(0.f, child->natural_width - (broken ? child->broken_width : child->narrow_width)) : natural_width;
    }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        bar_.prepare(style);
        Node* child = content();
        float width = child ? child->resolve(child->layout.width, -1, child->natural_width) : 0;
        content_ = child ? child->heightFor(width) : 0;
        Edges pad = padding();
        rect.height = std::min(view_, content_) + pad.top + pad.bottom;
        rect.width = width + (content_ > view_ ? bar_.space() : 0) + pad.left + pad.right;
    }

    float heightFor(float width) override {
        Node* child = content();
        if (!child || width == natural_width) return natural_height;
        Edges pad = padding();
        return std::min(view_, contentHeight(*child, width - pad.left - pad.right, view_)) + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Node* child = content();
        Rect in = inner();
        content_ = child ? contentHeight(*child, in.width, in.height) : 0;
        clampOffset();
        if (!child) return;
        child->rect.width = childWidth(*child, in.width - (overflows() ? bar_.space() : 0));
        child->rect.height = content_;
        child->place(in.x, std::round(in.y - offset_));
        placeBar();
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (!overflows()) {
            Node::paint(list, style);
            return;
        }
        Rect in = inner();
        list.pushClip(in.x, in.y, in.width, in.height);
        Node::paint(list, style);
        bar_.draw(list, style, true);
        list.popClip();
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden) return nullptr;
        if (overflows()) {
            Rect in = inner();
            if (!in.contains(x, y)) return nullptr;
            if (bar_.shown() && x >= barLeft()) return this;
        }
        return Node::hit(x, y);
    }

    bool changed() const override { return offset_ != shown_offset_ || Node::changed(); }

    void synced() override {
        shown_offset_ = offset_;
        Node::synced();
    }

    bool shows(float x, float y) const override { return !overflows() || (inner().contains(x, y) && (!bar_.shown() || x < barLeft())); }

    void press(float, float y, int, bool) override {
        Rect t = thumb();
        grab_ = y >= t.y && y < t.y + t.height ? y - t.y : t.height / 2;
        drag(0, y);
    }

    void drag(float, float y) override {
        Rect track = trackRect();
        Rect top = bar_.thumbOf(track, inner().height, content_, 0);
        float room = bar_.thumbOf(track, inner().height, content_, maxOffset()).y - top.y;
        if (room <= 0) return;
        offset_ = (y - grab_ - top.y) / room * maxOffset();
        clampOffset();
    }

    bool wheel(float x, float y, float amount) override {
        if (overflows() && !inner().contains(x, y)) return false;
        if (Node::wheel(x, y, amount)) return true;
        return moveTo(offset_ + amount);
    }

    bool reveal(const Node* target) override {
        if (Node::reveal(target)) return true;
        bool inside = false;
        for (const NodePtr& child : children) inside = inside || owns(*child, target);
        if (!inside) return false;
        const Rect& r = target->rect;
        Rect in = inner();
        if (r.y < in.y + margin_ || r.height + 2 * margin_ > in.height) return moveTo(offset_ + r.y - in.y - margin_);
        if (r.y + r.height > in.y + in.height - margin_) return moveTo(offset_ + r.y + r.height - in.y - in.height + margin_);
        return false;
    }

protected:
    Rect inner() const {
        Edges pad = padding();
        return Rect{rect.x + pad.left, rect.y + pad.top, std::max(0.f, rect.width - pad.left - pad.right), std::max(0.f, rect.height - pad.top - pad.bottom)};
    }

    Node* content() const { return children.empty() || children.front()->layout.hidden ? nullptr : children.front().get(); }

    static float childWidth(const Node& child, float room) {
        room = std::max(0.f, room);
        return child.resolve(child.layout.width, room, child.stretches() ? room : child.fitsParent() ? std::min(room, child.natural_width) : child.natural_width);
    }

    float contentHeight(Node& child, float width, float limit) const {
        float height = child.heightFor(childWidth(child, width));
        return height > limit ? child.heightFor(childWidth(child, width - bar_.space())) : height;
    }

    float barLeft() const {
        Rect in = inner();
        return in.x + in.width - bar_.margins().right - bar_.width();
    }

    Rect trackRect() const {
        Rect in = inner();
        return Rect{barLeft(), in.y, bar_.width(), in.height};
    }

    void placeBar() { bar_.place(trackRect(), inner().height, content_, offset_); }

    bool overflows() const { return content_ > inner().height + 0.01f; }

    float maxOffset() const { return overflows() ? content_ - inner().height : 0; }

    void clampOffset() { offset_ = std::clamp(offset_, 0.f, maxOffset()); }

    float view_ = 0;
    float content_ = 0;
    float offset_ = 0;
    float margin_ = 0;
    ScrollBar bar_;

private:
    bool moveTo(float offset) {
        float before = offset_;
        offset_ = offset;
        clampOffset();
        return offset_ != before;
    }

    Rect thumb() const { return bar_.thumbOf(trackRect(), inner().height, content_, offset_); }

    float shown_offset_ = 0;
    float grab_ = 0;
};

class Grid : public Node {
public:
    const char* type() const override { return "grid"; }

    bool stretches() const override { return true; }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        std::vector<Node*> shown = visible();
        std::size_t count = columnCount();
        std::vector<float> widths(count, 0);
        for (std::size_t i = 0; i < shown.size(); ++i) widths[i % count] = std::max(widths[i % count], shown[i]->natural_width);
        float width = 0;
        for (std::size_t c = 0; c < count; ++c) {
            const Track* t = track(c);
            width += t && t->unit == Track::Unit::Px ? t->value : widths[c];
        }
        Edges pad = padding();
        rect.width = width + columnGap() * static_cast<float>(count > 0 ? count - 1 : 0) + pad.left + pad.right;
        rect.height = rowsHeight(shown, widths) + pad.top + pad.bottom;
    }

    float heightFor(float width) override {
        Edges pad = padding();
        std::vector<Node*> shown = visible();
        return rowsHeight(shown, columnWidths(width - pad.left - pad.right)) + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Edges pad = padding();
        std::vector<Node*> shown = visible();
        std::vector<float> widths = columnWidths(rect.width - pad.left - pad.right);
        std::size_t count = widths.size();
        float top = y + pad.top;
        for (std::size_t start = 0; start < shown.size(); start += count) {
            float height = 0;
            for (std::size_t i = start; i < std::min(shown.size(), start + count); ++i) height = std::max(height, shown[i]->heightFor(widths[i - start]));
            float left = x + pad.left;
            for (std::size_t i = start; i < std::min(shown.size(), start + count); ++i) {
                Node& child = *shown[i];
                child.rect.width = widths[i - start];
                child.rect.height = height;
                child.place(std::round(left), std::round(top));
                left += widths[i - start] + columnGap();
            }
            top += height + rowGap();
        }
    }

private:
    std::vector<Node*> visible() const {
        std::vector<Node*> out;
        for (const NodePtr& child : children)
            if (!child->layout.hidden) out.push_back(child.get());
        return out;
    }

    std::size_t columnCount() const { return std::max<std::size_t>(1, layout.columns.size()); }

    const Track* track(std::size_t c) const { return c < layout.columns.size() ? &layout.columns[c] : nullptr; }

    float columnGap() const { return std::max(0.f, resolve(layout.column_gap, -1, 0)); }

    float rowGap() const { return std::max(0.f, resolve(layout.row_gap, -1, 0)); }

    std::vector<float> columnWidths(float room) const {
        std::size_t count = columnCount();
        std::vector<float> widths(count, 0);
        std::vector<float> natural(count, 0);
        std::vector<Node*> shown = visible();
        for (std::size_t i = 0; i < shown.size(); ++i) natural[i % count] = std::max(natural[i % count], shown[i]->natural_width);
        float left = std::max(0.f, room - columnGap() * static_cast<float>(count - 1));
        float fr = 0;
        for (std::size_t c = 0; c < count; ++c) {
            const Track* t = track(c);
            if (!t || t->unit == Track::Unit::Fr) {
                fr += t ? t->value : 1;
                continue;
            }
            widths[c] = t->unit == Track::Unit::Px ? t->value : t->unit == Track::Unit::Percent ? room * t->value / 100 : natural[c];
            left -= widths[c];
        }
        left = std::max(0.f, left);
        for (std::size_t c = 0; c < count; ++c) {
            const Track* t = track(c);
            if (!t || t->unit == Track::Unit::Fr) widths[c] = fr > 0 ? left * (t ? t->value : 1) / fr : 0;
        }
        return widths;
    }

    float rowsHeight(const std::vector<Node*>& shown, const std::vector<float>& widths) const {
        std::size_t count = widths.size();
        float total = 0;
        std::size_t rows = 0;
        for (std::size_t start = 0; start < shown.size(); start += count) {
            float height = 0;
            for (std::size_t i = start; i < std::min(shown.size(), start + count); ++i) height = std::max(height, shown[i]->heightFor(widths[i - start]));
            total += height;
            ++rows;
        }
        return total + rowGap() * static_cast<float>(rows > 0 ? rows - 1 : 0);
    }
};

class Root : public Box {
public:
    Root() : Box("window", false) {}

    Edges defaultPadding() const override { return Edges{kPadding, kPadding, kPadding, kPadding}; }

    void paintBox(DrawList& list, const TextStyle& style) const override { drawBox(list, style, rect, std::nullopt, nullptr, border(), false); }
};

ImagePtr closeIcon(Color color, int icon_size, float stroke) {
    struct Made {
        Color color;
        int size;
        float stroke;
        ImagePtr icon;
    };
    static std::vector<Made> made;
    for (const Made& m : made)
        if (m.color == color && m.size == icon_size && m.stroke == stroke) return m.icon;
    const int size = 2 * icon_size;
    Image icon;
    icon.id = nextImageId();
    icon.width = icon.height = size;
    icon.pixels.resize(size * size * 4);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            float away = static_cast<float>(std::min(std::abs(x - y), std::abs(x + y - size + 1))) / 1.41421356f;
            float alpha = static_cast<float>(color.a) / 255 * std::clamp(stroke + 0.6f - away, 0.f, 1.f);
            unsigned char* p = &icon.pixels[static_cast<std::size_t>(y * size + x) * 4];
            p[0] = static_cast<unsigned char>(static_cast<float>(color.r) * alpha);
            p[1] = static_cast<unsigned char>(static_cast<float>(color.g) * alpha);
            p[2] = static_cast<unsigned char>(static_cast<float>(color.b) * alpha);
            p[3] = static_cast<unsigned char>(255 * alpha);
        }
    if (made.size() >= 32) made.erase(made.begin());
    made.push_back({color, icon_size, stroke, std::make_shared<const Image>(std::move(icon))});
    return made.back().icon;
}

class TitleButton : public Node {
public:
    enum class Kind { Minimize, Maximize, Close };

    TitleButton(Kind kind, std::function<void()> on_click, std::function<bool()> maximized) : kind_(kind), on_click_(std::move(on_click)), maximized_(std::move(maximized)) {
        names.push_back(kind == Kind::Minimize ? "minimize" : kind == Kind::Maximize ? "maximize" : "close");
        part_name = kind == Kind::Minimize ? "minimize" : kind == Kind::Maximize ? "maximize" : "close";
    }

    const char* type() const override { return "titlebutton"; }

    bool shades() const override { return true; }

    std::optional<Color> background(const TextStyle& style) const override {
        if (look.background) return shaded(*this, *look.background);
        if (!hovered && !pressed) return std::nullopt;
        if (kind_ == Kind::Close) return pressed ? pressShade(kCloseHover) : kCloseHover;
        Color tint = textColor(style, false);
        tint.a = pressed ? 50 : 30;
        return tint;
    }

    void measure(const TextStyle&) override {
        rect.width = kTitleButtonWidth;
        rect.height = kTitleHeight;
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        Color color = kind_ == Kind::Close && hovered && !look.background ? Color{255, 255, 255, 255} : textColor(style, disabled);
        float size = std::round(look.font_size.unit == Length::Unit::Auto ? static_cast<float>(kTitleIcon) : font_size);
        float line = std::max(1.f, std::round(resolve(look.stroke_width, -1, 1)));
        float x = std::round(rect.x + (rect.width - size) / 2);
        float y = std::round(rect.y + (rect.height - size) / 2);
        BoxShape outline{{0, 0, 0, 0}, {line, line, line, line}};
        if (kind_ == Kind::Close) {
            list.image(x, y, size, size, closeIcon(color, static_cast<int>(size), line), ImagePlace{x, y, size, size, false, false}, BoxShape{});
        } else if (kind_ == Kind::Minimize) {
            list.rect(x, std::round(y + (size - line) / 2), size, line, color);
        } else if (maximized_()) {
            list.box(x, y + 2, size - 2, size - 2, color, outline);
            list.rect(x + 2, y, size - 2, line, color);
            list.rect(x + size - line, y, line, size - 2, color);
        } else {
            list.box(x, y, size, size, color, outline);
        }
    }

    bool clickable() const override { return true; }

    void click() override { on_click_(); }

private:
    Kind kind_;
    std::function<void()> on_click_;
    std::function<bool()> maximized_;
};

class TitleButtons : public Box {
public:
    TitleButtons() : Box("", true) {}

    Edges defaultPadding() const override { return Edges{}; }

    void measure(const TextStyle& style) override {
        layout.column_gap = Length{0, Length::Unit::Px};
        layout.align_items = Align::Stretch;
        layout.align_self = Align::Stretch;
        layout.margin[3] = Length{};
        layout.shrink = 0;
        Box::measure(style);
    }
};

class TitleBar : public Box {
public:
    TitleBar() : Box("titlebar", true) {}

    Edges defaultPadding() const override { return Edges{0, 0, 0, kBarPad}; }

    std::optional<Color> background(const TextStyle&) const override { return look.background.value_or(kBar); }

    void measure(const TextStyle& style) override {
        if (layout.align_items == Align::Auto) layout.align_items = Align::Center;
        Box::measure(style);
    }

    void fit(float width) {
        rect.width = width;
        float height = resolve(layout.height, -1, heightFor(width));
        if (layout.max_height.unit != Length::Unit::Auto) height = std::min(height, resolve(layout.max_height, -1, height));
        rect.height = std::round(std::max(height, resolve(layout.min_height, -1, 0)));
    }
};

class Page : public Scroll {
public:
    explicit Page(NodePtr content) : Scroll(0, std::move(content)) { margin_ = kPadding; }

    void setView(float width, float height) {
        width_ = width;
        height_ = height;
    }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        bar_.prepare(style);
    }

    void place(float x, float y) override {
        rect = Rect{x, y, width_, height_};
        Node& child = *children.front();
        float width = width_;
        content_ = child.heightFor(width);
        if (height_ <= 0) rect.height = content_;
        if (overflows()) content_ = child.heightFor(width -= bar_.space());
        clampOffset();
        child.rect.width = std::max(0.f, width);
        child.rect.height = std::max(content_, rect.height);
        child.place(x, std::round(y - offset_));
        placeBar();
    }

private:
    float width_ = 0;
    float height_ = 0;
};

class Entry : public Node {
public:
    Entry() : shortcut_("shortcut", false, Part::Kind::Text), mark_("mark"), arrow_("arrow") {}

    float indent = 0;
    float lead_room = -1;

    float leadWidth() const {
        float iw = iconWidth(icon_.get());
        return iw > 0 ? iw + iconGap(*this) : 0;
    }

    virtual void setWidth(float width) {
        rect.width = width;
        arrange();
    }

    const char* type() const override { return "item"; }

    bool shades() const override { return true; }

    Edges defaultPadding() const override { return Edges{kTextPadY, kTextPadX, kTextPadY, kTextPadX}; }

    std::optional<Color> background(const TextStyle& style) const override {
        return look.background ? shaded(*this, *look.background) : highlight(style, kHover);
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        arrange();
    }

protected:
    std::optional<Color> highlight(const TextStyle& style, Color plain) const {
        if (disabled || !(pressed || open || hovered)) return std::nullopt;
        if (style.surface) return pressed ? pressShade(*style.surface) : hoverShade(*style.surface);
        return pressed ? kPressed : plain;
    }

    Rect space(const Part* part) const {
        if (!part || !part->shown() || (part == &shortcut_ && part->text.empty())) return Rect{};
        Edges m = part->margins();
        bool text = part == &shortcut_;
        float width = part->outerWidth(text ? part->textWidth(row_style_) : 0);
        float height = part->outerHeight(text ? part->textHeight(row_style_) : 0);
        return Rect{m.left, m.top, std::max(0.f, width + m.left + m.right), std::max(0.f, height + m.top + m.bottom)};
    }

    float leadSpace() const { return lead_room >= 0 ? lead_room : leadWidth(); }

    void arrange() {
        Edges pad = padding();
        float top = rect.y + pad.top;
        float height = rect.height - pad.top - pad.bottom;
        if (iconWidth(icon_.get()) > 0) {
            icon_->rect.x = std::round(rect.x + pad.left + indent);
            icon_->rect.y = std::round(top + (height - icon_->rect.height) / 2);
        }
        if (left_) {
            Rect s = space(left_);
            Edges m = left_->margins();
            left_->at(rect.x + pad.left + m.left, top + (height - s.height) / 2 + m.top, s.width - m.left - m.right, s.height - m.top - m.bottom);
        }
        if (right_) {
            Rect s = space(right_);
            Edges m = right_->margins();
            right_->at(rect.x + rect.width - pad.right - s.width + m.left, top + (height - s.height) / 2 + m.top, s.width - m.left - m.right, s.height - m.top - m.bottom);
        }
    }

    void paintRow(DrawList& list, const TextStyle& style, const std::string& label) const {
        Edges pad = padding();
        if (hasFont(style) && !label.empty()) {
            drawText(list, style, rect.x + pad.left + indent + leadSpace(), textTop(*this, style), label, textColor(style, disabled));
            drawMnemonic(list, style, rect.x + pad.left + indent + leadSpace(), textTop(*this, style), label, mnemonic_at_, textColor(style, disabled));
        }
        if (iconWidth(icon_.get()) > 0) icon_->draw(list, style);
        if (left_) left_->draw(list, style);
        if (right_ && space(right_).width > 0) right_->draw(list, style);
    }

    void measureRow(const TextStyle& style, const std::string& label) {
        row_style_ = style;
        for (Node* part : parts) part->prepare(style);
        if (hasFont(style)) {
            Edges pad = padding();
            rect.width = pad.left + pad.right + indent + leadWidth() + textWidth(style, label);
            float right = space(right_).width;
            if (right > 0) rect.width += (right_ == &mark_ ? kGap : kShortcutGap) + right;
            rect.height = std::max(textHeight(style), iconHeight(icon_.get())) + pad.top + pad.bottom;
        } else {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
        }
    }

    Part shortcut_;
    Part mark_;
    Part arrow_;
    Part* left_ = nullptr;
    Part* right_ = nullptr;
    NodePtr icon_;
    TextStyle row_style_;
    int mnemonic_at_ = -1;
};

class Item : public Entry {
public:
    Item(NodePtr icon, std::string label, std::string shortcut, std::function<void()> on_click) : label_(std::move(label)), keys_(parseShortcut(shortcut)), on_click_(std::move(on_click)) {
        mnemonic = parseMnemonic(label_, mnemonic_at_);
        shortcut_.text = std::move(shortcut);
        parts = {&shortcut_};
        right_ = &shortcut_;
        setIcon(std::move(icon));
    }

    void setIcon(NodePtr icon) override {
        swapPart(parts, icon_.get(), icon.get());
        icon_ = std::move(icon);
    }

    void measure(const TextStyle& style) override { measureRow(style, label_); }

    void paint(DrawList& list, const TextStyle& style) const override { paintRow(list, style, label_); }

    bool clickable() const override { return true; }

    void click() override {
        auto run = on_click_;
        if (run) run();
    }

    void setShortcut(const std::string& keys) override {
        shortcut_.text = keys;
        keys_ = parseShortcut(keys);
    }

    std::string shortcutError() const override { return !shortcut_.text.empty() && keys_.key == Key::None ? "Unknown shortcut: " + shortcut_.text + " (" + label_ + ")\n" : ""; }

    Node* findShortcut(const Event& e) override { return isEnabled() && keys_.matches(e) ? this : nullptr; }

private:
    std::string label_;
    Shortcut keys_;
    std::function<void()> on_click_;
    bool addOnClick(std::function<void()> f) override {
        chain(on_click_, std::move(f));
        return true;
    }
};

class CheckItem : public Entry {
public:
    CheckItem(std::string label, std::string shortcut, bool& value) : label_(std::move(label)), keys_(parseShortcut(shortcut)), value_(value), shown_(value) {
        mnemonic = parseMnemonic(label_, mnemonic_at_);
        shortcut_.text = std::move(shortcut);
        parts = {&mark_, &shortcut_};
        left_ = &mark_;
        right_ = &shortcut_;
    }

    void setShortcut(const std::string& keys) override {
        shortcut_.text = keys;
        keys_ = parseShortcut(keys);
    }

    std::string shortcutError() const override { return !shortcut_.text.empty() && keys_.key == Key::None ? "Unknown shortcut: " + shortcut_.text + " (" + label_ + ")\n" : ""; }

    Node* findShortcut(const Event& e) override { return isEnabled() && keys_.matches(e) ? this : nullptr; }

    void measure(const TextStyle& style) override { measureRow(style, label_); }

    void paint(DrawList& list, const TextStyle& style) const override { paintRow(list, style, label_); }

    bool checked() const override { return value_; }

    bool clickable() const override { return true; }

    void click() override {
        value_ = !value_;
        if (on_change_) on_change_();
    }

    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }

    bool changed() const override { return value_ != shown_; }

    void synced() override { shown_ = value_; }

private:
    std::string label_;
    Shortcut keys_;
    bool& value_;
    bool shown_;
    std::function<void()> on_change_;
};

class ItemList : public Entry {
public:
    explicit ItemList(std::vector<std::string> list) : list_(std::move(list)) {
        values.items = &list_;
        values.index = &picked_;
        rebuild();
    }

    const char* type() const override { return "itemlist"; }

    bool addOnClick(std::function<void()> f) override {
        on_pick = [f = std::move(f)](int) { f(); };
        return true;
    }

    std::optional<Color> background(const TextStyle&) const override { return std::nullopt; }

    void rebuild() {
        children.clear();
        for (std::size_t i = 0; i < list_.size(); ++i) {
            std::string shown;
            for (char c : list_[i]) shown += c == '&' ? std::string("&&") : std::string(1, c);
            children.push_back(std::make_unique<Item>(nullptr, shown, std::string(), [this, i] {
                picked_ = static_cast<int>(i);
                picked_text = list_[i];
                if (on_pick) on_pick(picked_);
            }));
        }
    }

    void repick() {
        picked_ = -1;
        for (std::size_t i = 0; i < list_.size() && !picked_text.empty(); ++i)
            if (list_[i] == picked_text) {
                picked_ = static_cast<int>(i);
                break;
            }
    }

    std::function<void(int)> on_pick;
    std::string picked_text;

    void measure(const TextStyle& style) override {
        rect.width = 0;
        rect.height = 0;
        for (const NodePtr& child : children) {
            static_cast<Entry&>(*child).indent = indent;
            child->prepare(style);
            if (child->layout.hidden) continue;
            rect.width = std::max(rect.width, child->rect.width);
            rect.height += child->rect.height;
        }
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        for (const NodePtr& child : children) {
            if (child->layout.hidden) continue;
            child->place(x, y);
            y += child->rect.height;
        }
    }

    void setWidth(float width) override {
        rect.width = width;
        for (const NodePtr& child : children) static_cast<Entry&>(*child).setWidth(width);
    }

private:
    std::vector<std::string> list_;
    int picked_ = -1;
};

class Separator : public Node {
public:
    const char* type() const override { return "separator"; }

    Edges defaultPadding() const override { return Edges{(kSeparatorHeight - 1) / 2, kTextPadX - kPanelPad, (kSeparatorHeight - 1) / 2, kTextPadX - kPanelPad}; }

    void measure(const TextStyle&) override {
        Edges pad = padding();
        rect.width = pad.left + pad.right;
        rect.height = pad.top + std::max(0.f, resolve(look.stroke_width, -1, 1)) + pad.bottom;
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        Edges pad = padding();
        float width = rect.width - pad.left - pad.right;
        float height = rect.height - pad.top - pad.bottom;
        if (width > 0 && height > 0) list.rect(rect.x + pad.left, rect.y + pad.top, width, height, look.color ? textColor(style, false) : kBorder);
    }
};

class Spacer : public Node {
public:
    const char* type() const override { return "spacer"; }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        rect.width = std::max(0.f, resolve(layout.width, -1, 0));
        rect.height = std::max(0.f, resolve(layout.height, -1, 0));
    }
};

class Menu : public Entry {
public:
    explicit Menu(std::string title) : title_(std::move(title)), popup_("popup") {
        parts = {&popup_, &arrow_};
        mnemonic = parseMnemonic(title_, mnemonic_at_);
    }

    bool context = false;

    const char* alias() const override { return nested_ ? "item" : ""; }

    void measure(const TextStyle& style) override {
        bool has_check = false;
        for (const NodePtr& child : children) has_check = has_check || dynamic_cast<CheckItem*>(child.get());
        for (const NodePtr& child : children) {
            if (auto* entry = dynamic_cast<Entry*>(child.get())) entry->indent = has_check ? kCheckIndent : 0;
            if (auto* sub = dynamic_cast<Menu*>(child.get())) sub->nested_ = true;
        }
        Node::measure(style);
        right_ = nested_ ? &arrow_ : nullptr;
        popup_.prepare(style);
        if (nested_) {
            measureRow(style, title_);
        } else if (hasFont(style)) {
            Edges pad = padding();
            rect.width = textWidth(style, title_) + pad.left + pad.right;
            rect.height = textHeight(style) + pad.top + pad.bottom;
        } else {
            rect.width = kTitleWidth;
            rect.height = kWidgetHeight;
        }
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (nested_) {
            paintRow(list, style, title_);
            return;
        }
        if (hasFont(style) && !title_.empty()) {
            float tw = textWidth(style, title_);
            drawText(list, style, rect.x + (rect.width - tw) / 2, textTop(*this, style), title_, textColor(style, disabled));
            drawMnemonic(list, style, rect.x + (rect.width - tw) / 2, textTop(*this, style), title_, mnemonic_at_, textColor(style, disabled));
        }
    }

    const char* type() const override { return "menu"; }

    std::optional<Color> background(const TextStyle& style) const override {
        return look.background && look.background_state ? look.background : highlight(style, open && !nested_ ? kIdle : kHover);
    }

    Edges border() const override { return Edges{}; }

    Color defaultBorderColor(const TextStyle&) const override { return kBorder; }

    void paintBox(DrawList& list, const TextStyle& style) const override {
        std::optional<Color> fill = background(style);
        if (style.animation) fill = glideBackground(*this, fill, *style.animation);
        drawFill(list, rect, fill, look.background_state ? look.gradient : nullptr, Edges{}, false);
    }

    Node* hit(float x, float y) override { return isEnabled() && !layout.hidden && rect.contains(x, y) ? this : nullptr; }

    bool clickable() const override { return true; }

    bool changed() const override { return open && Node::changed(); }

    bool opensPopup() const override { return true; }

    void openPopup() override {
        std::function<void()> run = on_open_;
        if (run) run();
        for (const NodePtr& child : children)
            if (auto* list = dynamic_cast<ItemList*>(child.get())) list->rebuild();
        open = true;
    }

    bool addOnOpen(std::function<void()> f) override {
        chain(on_open_, std::move(f));
        return true;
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
        Edges pad = popup_.padding();
        Edges m = popup_.margins();
        float inner = 0;
        float content = 0;
        float lead = 0;
        for (const NodePtr& entry : children)
            if (auto* e = dynamic_cast<Entry*>(entry.get()); e && !e->layout.hidden) lead = std::max(lead, e->leadWidth());
        for (const NodePtr& entry : children) {
            if (entry->layout.hidden) continue;
            float extra = 0;
            if (auto* e = dynamic_cast<Entry*>(entry.get())) {
                extra = lead - e->leadWidth();
                e->lead_room = lead;
            }
            inner = std::max(inner, entry->rect.width + extra);
            content += entry->rect.height;
        }
        float width = popup_.outerWidth(std::max(nested_ ? kTitleWidth : rect.width, inner));
        float height = popup_.outerHeight(content);
        float view_width = static_cast<float>(viewport.width);
        float view_height = static_cast<float>(viewport.height);
        float x = rect.x + m.left;
        float y = rect.y + rect.height + m.top;
        if (nested_) {
            x = rect.x + rect.width + m.left;
            y = rect.y - pad.top;
            bool fits = x + width + m.right <= view_width;
            float before = rect.x - width - m.right;
            if (!fits && before >= 0) {
                x = before;
                fits = true;
            }
            if (!fits) {
                y = rect.y + rect.height + m.top;
                if (y + height + m.bottom > view_height && rect.y - height - m.bottom >= 0) y = rect.y - height - m.bottom;
            }
            if (y + height + m.bottom > view_height) y = std::max(0.f, view_height - height - m.bottom);
        }
        if (context && y + height + m.bottom > view_height) y = rect.y - height - m.bottom >= 0 ? rect.y - height - m.bottom : std::max(0.f, view_height - height - m.bottom);
        if (x + width + m.right > view_width) x = std::max(0.f, view_width - width - m.right);
        panel_ = Rect{x, y, width, height};
        popup_.rect = panel_;
        float cy = y + pad.top;
        float room = std::max(0.f, width - pad.left - pad.right);
        for (const NodePtr& entry : children) {
            if (entry->layout.hidden) continue;
            entry->place(x + pad.left, cy);
            if (auto* e = dynamic_cast<Entry*>(entry.get()))
                e->setWidth(room);
            else
                entry->rect.width = room;
            cy += entry->rect.height;
        }
        Node::layoutOverlay(style, viewport);
    }

    void paintOverlay(DrawList& list, const TextStyle& style) const override {
        if (!open) return;
        TextStyle own = styled(style);
        if (look.color_state) {
            own.color = style.color;
            own.color_state = style.color_state;
        }
        list.pushOpacity(look.opacity);
        popup_.draw(list, own);
        TextStyle inside = popup_.styled(own);
        inside.surface = surfaceOf(popup_.look.background, popup_.look.gradient);
        for (const NodePtr& entry : children) entry->draw(list, inside);
        list.popOpacity();
        for (const NodePtr& entry : children) entry->paintOverlay(list, inside);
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
    std::function<void()> on_open_;
    std::string title_;
    Part popup_;
    Rect panel_;
    bool nested_ = false;
};

class MenuBar : public Node {
public:
    const char* type() const override { return "menubar"; }

    Edges defaultPadding() const override { return Edges{0, kBarPad, 0, kBarPad}; }

    std::optional<Color> background(const TextStyle&) const override { return look.background.value_or(kBar); }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        float height = children.empty() ? (hasFont(style) ? textHeight(style) + 2 * kTextPadY : kWidgetHeight) : 0;
        for (const NodePtr& child : children)
            if (!child->layout.hidden) height = std::max(height, child->rect.height);
        Edges pad = padding();
        rect.height = height + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Edges pad = padding();
        float room = rect.height - pad.top - pad.bottom;
        float gap = std::max(0.f, resolve(layout.column_gap, -1, 0));
        float used = 0;
        float grow = 0;
        int shown = 0;
        for (const NodePtr& child : children) {
            if (child->layout.hidden) continue;
            child->rect.width = child->natural_width;
            child->rect.height = child->natural_height;
            used += child->rect.width;
            grow += std::max(0.f, child->layout.grow);
            ++shown;
        }
        if (shown > 1) used += gap * static_cast<float>(shown - 1);
        float spare = std::max(0.f, rect.width - pad.left - pad.right - used);
        float cx = x + pad.left;
        for (const NodePtr& child : children) {
            if (child->layout.hidden) continue;
            if (grow > 0 && child->layout.grow > 0) child->rect.width += std::floor(spare * child->layout.grow / grow);
            child->place(std::round(cx), std::round(y + pad.top + (room - child->rect.height) / 2));
            cx += child->rect.width + gap;
        }
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        TextStyle own = style;
        own.surface = surfaceOf(look.background, look.gradient);
        Node::paint(list, own);
    }
};

class ComboBox;

class Option : public Entry {
public:
    Option(ComboBox& owner, int at) : index(at), owner_(owner) {
        parts = {&mark_};
        right_ = &mark_;
    }

    const char* type() const override { return "option"; }

    void measure(const TextStyle& style) override;

    void paint(DrawList& list, const TextStyle& style) const override;

    bool checked() const override;

    bool clickable() const override { return true; }

    void click() override;

    void point();

    int index;

private:
    ComboBox& owner_;
};

class ComboBox : public Node {
public:
    ComboBox(int& selected, std::vector<std::string>* list, std::vector<std::string> own, std::function<void()> on_change)
        : selected_(selected), own_(std::move(own)), list_(list ? list : &own_), on_change_(std::move(on_change)), arrow_("arrow"), popup_("popup"), shown_(selected) {
        if (list) shown_list_ = *list;
        parts = {&arrow_, &popup_, &bar_.node()};
    }

    void syncParts() override {
        bar_.node().hovered = false;
        bar_.node().pressed = false;
    }

    const char* type() const override { return "dropdown"; }

    bool shades() const override { return true; }

    std::optional<Color> background(const TextStyle&) const override {
        if (!look.background) return disabled ? kIdle : pressed ? kPressed : hovered || open ? kHover : kIdle;
        return shaded(*this, *look.background);
    }

    Edges defaultPadding() const override { return Edges{kTextPadY, kTextPadX, kTextPadY, kTextPadX}; }

    Color defaultBorderColor(const TextStyle&) const override { return focused && !open && !disabled ? kAccent : kBorder; }

    bool shows(float, float) const override { return false; }

    int count() const { return static_cast<int>(list_->size()); }

    int selected() const { return selected_; }

    const std::string& item(int index) const {
        static const std::string none;
        return index >= 0 && index < count() ? (*list_)[static_cast<std::size_t>(index)] : none;
    }

    void measure(const TextStyle& style) override {
        fresh_ = false;
        fit();
        font_size = static_cast<float>(style.size);
        if (open) Node::measure(style);
        arrow_.prepare(style);
        popup_.prepare(style);
        bar_.prepare(popup_.styled(style));
        if (!hasFont(style)) {
            rect.width = kWidgetWidth;
            rect.height = kWidgetHeight;
            return;
        }
        float widest = 0;
        for (const std::string& text : *list_) widest = std::max(widest, textWidth(style, text));
        Edges pad = padding();
        float arrow = arrowSpace();
        rect.width = pad.left + widest + (arrow > 0 ? gap() + arrow : 0) + pad.right;
        rect.height = textHeight(style) + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Edges pad = padding();
        Edges m = arrow_.margins();
        float width = arrow_.outerWidth(0);
        float height = arrow_.outerHeight(0);
        arrow_.at(std::round(rect.x + rect.width - pad.right - m.right - width), std::round(rect.y + (rect.height - height - m.top - m.bottom) / 2 + m.top), width, height);
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        Edges pad = padding();
        float arrow = arrowSpace();
        float end = rect.x + rect.width - pad.right - (arrow > 0 ? arrow + gap() : 0);
        const std::string& text = item(selected_);
        float room = std::round(end) - rect.x - pad.left;
        if (hasFont(style) && !text.empty() && room > 0) {
            list.pushClip(rect.x + pad.left, rect.y, room, rect.height);
            drawText(list, style, rect.x + pad.left + std::max(0.f, room - textWidth(style, text)) * alignFactor(look.align.value_or(TextAlign::Left)), textTop(*this, style), text, textColor(style, disabled));
            list.popClip();
        }
        arrow_.draw(list, style);
    }

    Node* hit(float x, float y) override { return isEnabled() && !layout.hidden && rect.contains(x, y) ? this : nullptr; }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    bool key(const Event& e, Window&) override {
        if (disabled || e.ctrl || e.alt) return false;
        bool arrow = e.key == Key::Up || e.key == Key::Down;
        if (!open) {
            if (!arrow && e.key != Key::Enter && e.key != Key::Space) return false;
            openPopup();
            return true;
        }
        int last = count() - 1;
        if (arrow && last >= 0) move(active_ < 0 ? (e.key == Key::Down ? 0 : last) : std::clamp(active_ + (e.key == Key::Down ? 1 : -1), 0, last));
        if (e.key == Key::Enter) {
            if (active_ >= 0 && active_ <= last)
                choose(active_);
            else
                open = false;
        }
        return arrow || e.key == Key::Enter;
    }

    void choose(int index) {
        int before = selected_;
        selected_ = index;
        open = false;
        if (index != before && on_change_) on_change_();
    }

    void light(int index) {
        active_ = index;
        for (const NodePtr& child : children) child->open = static_cast<Option&>(*child).index == active_;
    }

    bool changed() const override {
        return selected_ != shown_ || open != shown_open_ || active_ != shown_active_ || offset_ != shown_offset_ || fresh_ || (list_ != &own_ && *list_ != shown_list_) ||
               (open && Node::changed());
    }

    void synced() override {
        shown_ = selected_;
        shown_open_ = open;
        shown_active_ = active_;
        shown_offset_ = offset_;
        if (list_ != &own_ && *list_ != shown_list_) shown_list_ = *list_;
        Node::synced();
    }

    bool wheel(float x, float y, float amount) override {
        if (!open || !panel_.contains(x, y)) return false;
        float before = offset_;
        offset_ = std::clamp(offset_ + amount, 0.f, std::max(0.f, content_ - view_.height));
        return offset_ != before;
    }

    bool opensPopup() const override { return true; }

    void openPopup() override {
        fit();
        open = true;
        offset_ = 0;
        move(selected_ >= 0 && selected_ < count() ? selected_ : -1);
    }

    void layoutOverlay(const TextStyle&, const Size& viewport) override {
        if (!open) return;
        Edges pad = popup_.padding();
        Edges m = popup_.margins();
        float inner = 0;
        float content = 0;
        for (const NodePtr& child : children) {
            if (child->layout.hidden) continue;
            inner = std::max(inner, child->rect.width);
            content += child->rect.height;
        }
        float width = std::max(rect.width, popup_.outerWidth(inner));
        float view_width = static_cast<float>(viewport.width);
        float below = static_cast<float>(viewport.height) - rect.y - rect.height - m.top;
        float above = rect.y - m.bottom;
        float height = popup_.outerHeight(content);
        bool down = height <= below || below >= above;
        height = std::max(0.f, std::min(height, down ? below : above));
        float x = rect.x;
        if (x + width > view_width) x = std::max(0.f, view_width - width);
        float y = down ? rect.y + rect.height + m.top : rect.y - m.bottom - height;
        panel_ = Rect{x, y, width, height};
        popup_.rect = panel_;
        view_ = Rect{x + pad.left, y + pad.top, std::max(0.f, width - pad.left - pad.right), std::max(0.f, height - pad.top - pad.bottom)};
        content_ = content;
        bool bar = overflows();
        if (reveal_ && active_ >= 0 && active_ < count() && !children[static_cast<std::size_t>(active_)]->layout.hidden) {
            float top = 0;
            for (int i = 0; i < active_; ++i)
                if (!children[static_cast<std::size_t>(i)]->layout.hidden) top += children[static_cast<std::size_t>(i)]->rect.height;
            float step = children[static_cast<std::size_t>(active_)]->rect.height;
            if (top < offset_) offset_ = top;
            if (top + step > offset_ + view_.height) offset_ = top + step - view_.height;
        }
        reveal_ = false;
        offset_ = std::clamp(offset_, 0.f, bar ? content - view_.height : 0.f);
        Edges bm = bar_.margins();
        bar_.place(Rect{view_.x + view_.width - bm.right - bar_.width(), view_.y, bar_.width(), view_.height}, view_.height, content, offset_);
        float cy = std::round(view_.y - offset_);
        for (const NodePtr& child : children) {
            if (child->layout.hidden) continue;
            child->place(view_.x, cy);
            static_cast<Entry&>(*child).setWidth(bar ? view_.width - bar_.space() : view_.width);
            cy += child->rect.height;
        }
    }

    void paintOverlay(DrawList& list, const TextStyle& style) const override {
        if (!open) return;
        TextStyle own = styled(style);
        list.pushOpacity(look.opacity);
        popup_.draw(list, own);
        TextStyle inside = popup_.styled(own);
        inside.surface = surfaceOf(popup_.look.background, popup_.look.gradient);
        list.pushClip(view_.x, view_.y, view_.width, view_.height);
        for (const NodePtr& child : children)
            if (child->rect.y < view_.y + view_.height && child->rect.y + child->rect.height > view_.y) child->draw(list, inside);
        list.popClip();
        if (overflows()) bar_.draw(list, inside, false);
        list.popOpacity();
    }

    Node* hitOverlay(float x, float y) override {
        if (!open || !view_.contains(x, y) || (overflows() && bar_.shown() && x >= bar_.track().x - bar_.margins().left)) return nullptr;
        for (auto it = children.rbegin(); it != children.rend(); ++it)
            if (Node* found = (*it)->hit(x, y)) return found;
        return nullptr;
    }

    bool overlayContains(float x, float y) const override { return open && panel_.contains(x, y); }

    bool hasOpenPopup() const override { return open; }

    void closePopups() override { open = false; }

private:
    void move(int index) {
        light(index);
        for (const NodePtr& child : children) child->hovered = false;
        reveal_ = true;
    }

    bool overflows() const { return content_ > view_.height + 0.01f; }

    void fit() {
        std::size_t want = list_->size();
        while (children.size() > want) {
            spare_.push_back(std::move(children.back()));
            children.pop_back();
        }
        while (children.size() < want) {
            NodePtr option;
            if (spare_.empty()) {
                option = std::make_unique<Option>(*this, 0);
            } else {
                option = std::move(spare_.back());
                spare_.pop_back();
            }
            auto& entry = static_cast<Option&>(*option);
            entry.index = static_cast<int>(children.size());
            entry.open = entry.index == active_;
            entry.hovered = false;
            children.push_back(std::move(option));
            fresh_ = fresh_ || open;
        }
        if (active_ >= count()) light(count() - 1);
    }

    float gap() const { return std::max(0.f, resolve(layout.column_gap, -1, kGap)); }

    float arrowSpace() const {
        if (!arrow_.shown()) return 0;
        Edges m = arrow_.margins();
        return std::max(0.f, arrow_.outerWidth(0) + m.left + m.right);
    }

    int& selected_;
    std::vector<std::string> own_;
    std::vector<std::string>* list_;
    std::function<void()> on_change_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    std::vector<std::string> shown_list_;
    std::vector<NodePtr> spare_;
    Part arrow_;
    Part popup_;
    ScrollBar bar_;
    Rect panel_;
    Rect view_;
    float content_ = 0;
    float offset_ = 0;
    float shown_offset_ = 0;
    int active_ = -1;
    int shown_;
    int shown_active_ = -1;
    bool shown_open_ = false;
    bool reveal_ = false;
    bool fresh_ = false;
};

void Option::measure(const TextStyle& style) {
    indent = 0;
    measureRow(style, owner_.item(index));
}

void Option::paint(DrawList& list, const TextStyle& style) const { paintRow(list, style, owner_.item(index)); }

bool Option::checked() const { return owner_.selected() == index; }

void Option::click() { owner_.choose(index); }

void Option::point() { owner_.light(index); }

class ListBox;

class ListItem : public Node {
public:
    ListItem(ListBox& owner, int index) : index(index), owner_(owner) {}

    const char* type() const override { return "listitem"; }

    bool checked() const override;

    Edges defaultPadding() const override { return Edges{kTextPadY, 10, kTextPadY, 10}; }

    void measure(const TextStyle& style) override;

    void paint(DrawList& list, const TextStyle& style) const override;

    bool clickable() const override { return true; }

    void press(float x, float y, int clicks, bool shift) override;

    Node* focusTarget() override;

    int index;

private:
    ListBox& owner_;
};

class ListBox : public Node {
public:
    ListBox(int& value, std::vector<std::string>* list, std::vector<std::string> own, int rows, std::function<void()> on_change, std::function<void()> on_open)
        : value_(value), own_(std::move(own)), list_(list ? list : &own_), rows_(std::max(1, rows)), on_change_(std::move(on_change)), on_open_(std::move(on_open)), shown_(value) {
        if (list) shown_list_ = *list;
        parts = {&bar_.node()};
        fit();
    }

    const char* type() const override { return "list"; }

    int count() const { return static_cast<int>(list_->size()); }

    int value() const { return value_; }

    const std::string& item(int index) const {
        static const std::string none;
        return index >= 0 && index < count() ? (*list_)[static_cast<std::size_t>(index)] : none;
    }

    void choose(int index) {
        if (index < 0 || index >= count()) return;
        reveal_ = true;
        if (index == value_) return;
        value_ = index;
        revealed_ = index;
        if (on_change_) on_change_();
    }

    void openItem(int index) {
        if (index >= 0 && index < count() && on_open_) on_open_();
    }

    void measure(const TextStyle& style) override {
        fit();
        Node::measure(style);
        bar_.prepare(style);
        Edges pad = padding();
        float widest = 0;
        content_ = 0;
        for (const NodePtr& child : children) {
            if (child->layout.hidden) continue;
            widest = std::max(widest, child->natural_width);
            content_ += child->natural_height;
        }
        row_ = children.empty() ? (hasFont(style) ? textHeight(style) : kWidgetHeight - 2 * kTextPadY) + 2 * kTextPadY : children.front()->natural_height;
        rect.width = widest + bar_.space() + pad.left + pad.right;
        rect.height = row_ * static_cast<float>(rows_) + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Rect in = inner();
        if (value_ != revealed_) {
            revealed_ = value_;
            reveal_ = true;
        }
        if (reveal_ && value_ >= 0 && value_ < count()) {
            Node& row = *children[static_cast<std::size_t>(value_)];
            float top = rowTop(value_);
            if (top < offset_) offset_ = top;
            if (top + row.natural_height > offset_ + in.height) offset_ = top + row.natural_height - in.height;
        }
        reveal_ = false;
        clampOffset();
        float width = std::max(0.f, in.width - (overflows() ? bar_.space() : 0));
        float cy = std::round(in.y - offset_);
        for (const NodePtr& child : children) {
            if (child->layout.hidden) continue;
            child->rect.width = width;
            child->rect.height = child->natural_height;
            child->place(in.x, cy);
            cy += child->rect.height;
        }
        bar_.place(trackRect(), in.height, content_, offset_);
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        Rect in = inner();
        list.pushClip(in.x, in.y, in.width, in.height);
        for (const NodePtr& child : children)
            if (!child->layout.hidden && child->rect.y < in.y + in.height && child->rect.y + child->rect.height > in.y) child->draw(list, style);
        if (overflows()) bar_.draw(list, style, true);
        list.popClip();
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden || !rect.contains(x, y)) return nullptr;
        Rect in = inner();
        if (!in.contains(x, y) || onBar(x)) return this;
        for (const NodePtr& child : children)
            if (Node* found = child->hit(x, y)) return found;
        return this;
    }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    void press(float x, float y, int, bool) override {
        grabbing_ = overflows() && onBar(x) && inner().contains(x, y);
        if (!grabbing_) return;
        Rect t = bar_.thumbOf(trackRect(), inner().height, content_, offset_);
        grab_ = y >= t.y && y < t.y + t.height ? y - t.y : t.height / 2;
        drag(x, y);
    }

    void drag(float, float y) override {
        if (!grabbing_) return;
        Rect track = trackRect();
        Rect top = bar_.thumbOf(track, inner().height, content_, 0);
        float room = bar_.thumbOf(track, inner().height, content_, maxOffset()).y - top.y;
        if (room <= 0) return;
        offset_ = (y - grab_ - top.y) / room * maxOffset();
        clampOffset();
    }

    bool wheel(float x, float y, float amount) override {
        if (!rect.contains(x, y) || !overflows()) return false;
        float before = offset_;
        offset_ += amount;
        clampOffset();
        return offset_ != before;
    }

    bool key(const Event& e, Window&) override {
        if (disabled || e.ctrl || e.alt) return false;
        int last = count() - 1;
        if (last < 0) return false;
        bool none = value_ < 0 || value_ > last;
        int page = std::max(1, static_cast<int>(inner().height / std::max(1.f, row_)) - 1);
        switch (e.key) {
            case Key::Down: choose(none ? 0 : std::min(last, value_ + 1)); return true;
            case Key::Up: choose(none ? last : std::max(0, value_ - 1)); return true;
            case Key::Home: choose(0); return true;
            case Key::End: choose(last); return true;
            case Key::PageDown: choose(none ? 0 : std::min(last, value_ + page)); return true;
            case Key::PageUp: choose(none ? 0 : std::max(0, value_ - page)); return true;
            case Key::Enter:
                if (!none && !e.repeat) openItem(value_);
                return !none;
            default: break;
        }
        char letter = 0;
        if (e.key >= Key::A && e.key <= Key::Z) letter = static_cast<char>('a' + (static_cast<int>(e.key) - static_cast<int>(Key::A)));
        if (e.key >= Key::Num0 && e.key <= Key::Num9) letter = static_cast<char>('0' + (static_cast<int>(e.key) - static_cast<int>(Key::Num0)));
        if (!letter) return false;
        for (int k = 1; k <= count(); ++k) {
            int i = ((none ? -1 : value_) + k) % count();
            const std::string& text = item(i);
            if (!text.empty() && std::tolower(static_cast<unsigned char>(text[0])) == letter) {
                choose(i);
                break;
            }
        }
        return true;
    }

    bool changed() const override { return value_ != shown_ || offset_ != shown_offset_ || (list_ != &own_ && *list_ != shown_list_) || Node::changed(); }

    void synced() override {
        shown_ = value_;
        shown_offset_ = offset_;
        if (list_ != &own_ && *list_ != shown_list_) shown_list_ = *list_;
        Node::synced();
    }

private:
    Rect inner() const {
        Edges pad = padding();
        return Rect{rect.x + pad.left, rect.y + pad.top, std::max(0.f, rect.width - pad.left - pad.right), std::max(0.f, rect.height - pad.top - pad.bottom)};
    }

    float barLeft() const {
        Rect in = inner();
        return in.x + in.width - bar_.margins().right - bar_.width();
    }

    bool onBar(float x) const { return overflows() && bar_.shown() && x >= barLeft() - bar_.margins().left; }

    Rect trackRect() const {
        Rect in = inner();
        return Rect{barLeft(), in.y, bar_.width(), in.height};
    }

    float rowTop(int index) const {
        float top = 0;
        for (int i = 0; i < index; ++i)
            if (!children[static_cast<std::size_t>(i)]->layout.hidden) top += children[static_cast<std::size_t>(i)]->natural_height;
        return top;
    }

    bool overflows() const { return content_ > inner().height + 0.01f; }

    float maxOffset() const { return overflows() ? content_ - inner().height : 0; }

    void clampOffset() { offset_ = std::clamp(offset_, 0.f, maxOffset()); }

    void fit() {
        std::size_t want = list_->size();
        while (children.size() > want) {
            children.back()->hovered = false;
            spare_.push_back(std::move(children.back()));
            children.pop_back();
        }
        while (children.size() < want) {
            NodePtr row;
            if (spare_.empty()) {
                row = std::make_unique<ListItem>(*this, 0);
            } else {
                row = std::move(spare_.back());
                spare_.pop_back();
            }
            static_cast<ListItem&>(*row).index = static_cast<int>(children.size());
            children.push_back(std::move(row));
        }
    }

    int& value_;
    std::vector<std::string> own_;
    std::vector<std::string>* list_;
    int rows_;
    std::function<void()> on_change_;
    std::function<void()> on_open_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    bool addOnOpen(std::function<void()> f) override {
        chain(on_open_, std::move(f));
        return true;
    }
    std::vector<std::string> shown_list_;
    std::vector<NodePtr> spare_;
    ScrollBar bar_;
    float content_ = 0;
    float offset_ = 0;
    float shown_offset_ = 0;
    float row_ = 0;
    float grab_ = 0;
    int shown_;
    int revealed_ = -2;
    bool reveal_ = false;
    bool grabbing_ = false;
};

bool ListItem::checked() const { return owner_.value() == index; }

void ListItem::measure(const TextStyle& style) {
    Edges pad = padding();
    const std::string& text = owner_.item(index);
    rect.width = (hasFont(style) ? textWidth(style, text) : kWidgetWidth) + pad.left + pad.right;
    rect.height = (hasFont(style) ? textHeight(style) : kWidgetHeight - 2 * kTextPadY) + pad.top + pad.bottom;
}

void ListItem::paint(DrawList& list, const TextStyle& style) const {
    const std::string& text = owner_.item(index);
    if (!hasFont(style) || text.empty()) return;
    Edges pad = padding();
    float room = rect.width - pad.left - pad.right;
    drawText(list, style, rect.x + pad.left + std::max(0.f, room - textWidth(style, text)) * alignFactor(look.align.value_or(TextAlign::Left)), textTop(*this, style), text, textColor(style, disabled));
}

void ListItem::press(float, float, int clicks, bool) {
    owner_.choose(index);
    if (clicks >= 2) owner_.openItem(index);
}

Node* ListItem::focusTarget() { return &owner_; }

class Tree;

class TreeRow : public Node {
public:
    TreeRow(Tree& owner, int index) : index(index), owner_(owner), indent_("indent"), arrow_("arrow") { parts = {&indent_, &arrow_}; }

    const char* type() const override { return "treeitem"; }

    bool checked() const override;

    bool expanded() const override;

    Edges defaultPadding() const override { return Edges{kTextPadY, 8, kTextPadY, 8}; }

    void measure(const TextStyle& style) override;

    void place(float x, float y) override;

    void paint(DrawList& list, const TextStyle& style) const override;

    bool clickable() const override { return true; }

    void press(float x, float y, int clicks, bool shift) override;

    Node* focusTarget() override;

    int index;

private:
    float gap() const { return std::max(0.f, resolve(layout.column_gap, -1, 6)); }

    Tree& owner_;
    Part indent_;
    Part arrow_;
    TextStyle style_;
    float text_x_ = 0;
};

class Tree : public Node {
public:
    struct Row {
        std::vector<std::size_t> path;
        int depth;
        int id;
        int parent;
    };

    Tree(int& value, std::vector<TreeNode>* items, std::vector<TreeNode> own, int rows, std::function<void()> on_change, std::function<void()> on_open)
        : value_(value), own_(std::move(own)), items_(items ? items : &own_), visible_(std::max(1, rows)), on_change_(std::move(on_change)), on_open_(std::move(on_open)), shown_(value) {
        shown_items_ = *items_;
        parts = {&bar_.node()};
        fit();
    }

    const char* type() const override { return "tree"; }

    int value() const { return value_; }

    int count() const { return static_cast<int>(rows_.size()); }

    const Row* row(int index) const { return index >= 0 && index < count() ? &rows_[static_cast<std::size_t>(index)] : nullptr; }

    TreeNode* nodeOf(int index) const {
        const Row* r = row(index);
        if (!r) return nullptr;
        std::vector<TreeNode>* level = items_;
        TreeNode* node = nullptr;
        for (std::size_t at : r->path) {
            if (at >= level->size()) return nullptr;
            node = &(*level)[at];
            level = &node->children;
        }
        return node;
    }

    int positionOf(int id) const {
        for (std::size_t i = 0; i < rows_.size(); ++i)
            if (rows_[i].id == id) return static_cast<int>(i);
        return -1;
    }

    void choose(int id) {
        if (id < 0) return;
        reveal_ = true;
        if (id == value_) return;
        value_ = id;
        revealed_ = id;
        if (on_change_) on_change_();
    }

    void openRow(int index) {
        if (row(index) && on_open_) on_open_();
    }

    void toggle(int index) {
        TreeNode* node = nodeOf(index);
        if (!node || node->children.empty()) return;
        setOpen(index, !node->open);
    }

    void setOpen(int index, bool open) {
        TreeNode* node = nodeOf(index);
        if (!node || node->children.empty() || node->open == open) return;
        node->open = open;
        int id = rows_[static_cast<std::size_t>(index)].id;
        if (!open && inside(index, positionOf(value_))) {
            flatten();
            choose(id);
            return;
        }
        flatten();
    }

    void measure(const TextStyle& style) override {
        fit();
        Node::measure(style);
        bar_.prepare(style);
        Edges pad = padding();
        float widest = 0;
        content_ = 0;
        for (const NodePtr& child : children) {
            if (child->layout.hidden) continue;
            widest = std::max(widest, child->natural_width);
            content_ += child->natural_height;
        }
        row_ = children.empty() ? (hasFont(style) ? textHeight(style) : kWidgetHeight - 2 * kTextPadY) + 2 * kTextPadY : children.front()->natural_height;
        rect.width = std::max(widest, kTreeWidth) + bar_.space() + pad.left + pad.right;
        rect.height = row_ * static_cast<float>(visible_) + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Rect in = inner();
        if (value_ != revealed_) {
            revealed_ = value_;
            reveal_ = true;
        }
        int at = positionOf(value_);
        if (reveal_ && at >= 0) {
            float top = rowTop(at);
            float h = children[static_cast<std::size_t>(at)]->natural_height;
            if (top < offset_) offset_ = top;
            if (top + h > offset_ + in.height) offset_ = top + h - in.height;
        }
        reveal_ = false;
        clampOffset();
        float width = std::max(0.f, in.width - (overflows() ? bar_.space() : 0));
        float cy = std::round(in.y - offset_);
        for (const NodePtr& child : children) {
            if (child->layout.hidden) continue;
            child->rect.width = width;
            child->rect.height = child->natural_height;
            child->place(in.x, cy);
            cy += child->rect.height;
        }
        bar_.place(trackRect(), in.height, content_, offset_);
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        Rect in = inner();
        list.pushClip(in.x, in.y, in.width, in.height);
        for (const NodePtr& child : children)
            if (!child->layout.hidden && child->rect.y < in.y + in.height && child->rect.y + child->rect.height > in.y) child->draw(list, style);
        if (overflows()) bar_.draw(list, style, true);
        list.popClip();
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden || !rect.contains(x, y)) return nullptr;
        Rect in = inner();
        if (!in.contains(x, y) || onBar(x)) return this;
        for (const NodePtr& child : children)
            if (Node* found = child->hit(x, y)) return found;
        return this;
    }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    void press(float x, float y, int, bool) override {
        grabbing_ = overflows() && onBar(x) && inner().contains(x, y);
        if (!grabbing_) return;
        Rect t = bar_.thumbOf(trackRect(), inner().height, content_, offset_);
        grab_ = y >= t.y && y < t.y + t.height ? y - t.y : t.height / 2;
        drag(x, y);
    }

    void drag(float, float y) override {
        if (!grabbing_) return;
        Rect track = trackRect();
        Rect top = bar_.thumbOf(track, inner().height, content_, 0);
        float room = bar_.thumbOf(track, inner().height, content_, maxOffset()).y - top.y;
        if (room <= 0) return;
        offset_ = (y - grab_ - top.y) / room * maxOffset();
        clampOffset();
    }

    bool wheel(float x, float y, float amount) override {
        if (!rect.contains(x, y) || !overflows()) return false;
        float before = offset_;
        offset_ += amount;
        clampOffset();
        return offset_ != before;
    }

    bool key(const Event& e, Window&) override {
        if (disabled || e.ctrl || e.alt) return false;
        refresh();
        int last = count() - 1;
        if (last < 0) return false;
        int at = positionOf(value_);
        bool none = at < 0;
        int page = std::max(1, static_cast<int>(inner().height / std::max(1.f, row_)) - 1);
        auto pick = [&](int index) { choose(rows_[static_cast<std::size_t>(std::clamp(index, 0, last))].id); };
        switch (e.key) {
            case Key::Down: pick(none ? 0 : at + 1); return true;
            case Key::Up: pick(none ? last : at - 1); return true;
            case Key::Home: pick(0); return true;
            case Key::End: pick(last); return true;
            case Key::PageDown: pick(none ? 0 : at + page); return true;
            case Key::PageUp: pick(none ? 0 : at - page); return true;
            case Key::Right:
                if (none) return true;
                if (!nodeOf(at)->children.empty()) {
                    if (!nodeOf(at)->open)
                        setOpen(at, true);
                    else
                        pick(at + 1);
                }
                return true;
            case Key::Left:
                if (none) return true;
                if (nodeOf(at)->open && !nodeOf(at)->children.empty())
                    setOpen(at, false);
                else if (rows_[static_cast<std::size_t>(at)].parent >= 0)
                    pick(rows_[static_cast<std::size_t>(at)].parent);
                return true;
            case Key::Enter:
                if (!none && !e.repeat) {
                    if (on_open_)
                        openRow(at);
                    else
                        toggle(at);
                }
                return !none;
            default: break;
        }
        char letter = 0;
        if (e.key >= Key::A && e.key <= Key::Z) letter = static_cast<char>('a' + (static_cast<int>(e.key) - static_cast<int>(Key::A)));
        if (e.key >= Key::Num0 && e.key <= Key::Num9) letter = static_cast<char>('0' + (static_cast<int>(e.key) - static_cast<int>(Key::Num0)));
        if (!letter) return false;
        for (int k = 1; k <= count(); ++k) {
            int i = ((none ? -1 : at) + k) % count();
            const std::string& text = nodeOf(i)->text;
            if (!text.empty() && std::tolower(static_cast<unsigned char>(text[0])) == letter) {
                pick(i);
                break;
            }
        }
        return true;
    }

    void refresh() {
        if (*items_ != flat_from_) flatten();
    }

    bool changed() const override { return value_ != shown_ || offset_ != shown_offset_ || *items_ != shown_items_ || Node::changed(); }

    void synced() override {
        shown_ = value_;
        shown_offset_ = offset_;
        if (*items_ != shown_items_) shown_items_ = *items_;
        Node::synced();
    }

private:
    static constexpr float kTreeWidth = 160;

    Rect inner() const {
        Edges pad = padding();
        return Rect{rect.x + pad.left, rect.y + pad.top, std::max(0.f, rect.width - pad.left - pad.right), std::max(0.f, rect.height - pad.top - pad.bottom)};
    }

    float barLeft() const {
        Rect in = inner();
        return in.x + in.width - bar_.margins().right - bar_.width();
    }

    bool onBar(float x) const { return overflows() && bar_.shown() && x >= barLeft() - bar_.margins().left; }

    Rect trackRect() const {
        Rect in = inner();
        return Rect{barLeft(), in.y, bar_.width(), in.height};
    }

    float rowTop(int index) const {
        float top = 0;
        for (int i = 0; i < index; ++i)
            if (!children[static_cast<std::size_t>(i)]->layout.hidden) top += children[static_cast<std::size_t>(i)]->natural_height;
        return top;
    }

    bool overflows() const { return content_ > inner().height + 0.01f; }

    float maxOffset() const { return overflows() ? content_ - inner().height : 0; }

    void clampOffset() { offset_ = std::clamp(offset_, 0.f, maxOffset()); }

    bool inside(int parent, int index) const {
        if (index < 0 || parent < 0) return false;
        for (int at = rows_[static_cast<std::size_t>(index)].parent; at >= 0; at = rows_[static_cast<std::size_t>(at)].parent)
            if (at == parent) return true;
        return false;
    }

    void walk(std::vector<TreeNode>& nodes, std::vector<std::size_t>& path, int parent, int& order, bool shown) {
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            TreeNode& node = nodes[i];
            int id = node.id >= 0 ? node.id : order;
            ++order;
            path.push_back(i);
            int here = parent;
            if (shown) {
                rows_.push_back(Row{path, static_cast<int>(path.size()) - 1, id, parent});
                here = static_cast<int>(rows_.size()) - 1;
            }
            walk(node.children, path, here, order, shown && node.open);
            path.pop_back();
        }
    }

    void flatten() {
        rows_.clear();
        int order = 0;
        std::vector<std::size_t> path;
        walk(*items_, path, -1, order, true);
        flat_from_ = *items_;
    }

    void fit() {
        flatten();
        std::size_t want = rows_.size();
        while (children.size() > want) {
            children.back()->hovered = false;
            spare_.push_back(std::move(children.back()));
            children.pop_back();
        }
        while (children.size() < want) {
            NodePtr row;
            if (spare_.empty()) {
                row = std::make_unique<TreeRow>(*this, 0);
            } else {
                row = std::move(spare_.back());
                spare_.pop_back();
            }
            static_cast<TreeRow&>(*row).index = static_cast<int>(children.size());
            children.push_back(std::move(row));
        }
    }

    int& value_;
    std::vector<TreeNode> own_;
    std::vector<TreeNode>* items_;
    int visible_;
    std::function<void()> on_change_;
    std::function<void()> on_open_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    bool addOnOpen(std::function<void()> f) override {
        chain(on_open_, std::move(f));
        return true;
    }
    std::vector<TreeNode> shown_items_;
    std::vector<TreeNode> flat_from_;
    std::vector<Row> rows_;
    std::vector<NodePtr> spare_;
    ScrollBar bar_;
    float content_ = 0;
    float offset_ = 0;
    float shown_offset_ = 0;
    float row_ = 0;
    float grab_ = 0;
    int shown_;
    int revealed_ = -2;
    bool reveal_ = false;
    bool grabbing_ = false;
};

bool TreeRow::checked() const {
    const Tree::Row* r = owner_.row(index);
    return r && r->id == owner_.value();
}

bool TreeRow::expanded() const {
    const TreeNode* node = owner_.nodeOf(index);
    return node && node->open && !node->children.empty();
}

void TreeRow::measure(const TextStyle& style) {
    style_ = style;
    indent_.prepare(style);
    arrow_.prepare(style);
    const Tree::Row* r = owner_.row(index);
    const TreeNode* node = owner_.nodeOf(index);
    if (node && !arrow_.look.mark_shape) arrow_.look.mark_shape = node->children.empty() ? MarkShape::None : node->open ? MarkShape::ChevronDown : MarkShape::ChevronRight;
    Edges pad = padding();
    float depth = r ? static_cast<float>(r->depth) : 0;
    float aw = arrow_.shown() ? arrow_.outerWidth(0) : 0;
    float tw = node && hasFont(style) ? textWidth(style, node->text) : 0;
    rect.width = pad.left + depth * indent_.outerWidth(0) + aw + gap() + tw + pad.right;
    float ah = arrow_.shown() ? arrow_.outerHeight(0) : 0;
    rect.height = std::max(ah, hasFont(style) ? textHeight(style) : kWidgetHeight - 2 * kTextPadY) + pad.top + pad.bottom;
}

void TreeRow::place(float x, float y) {
    rect.x = x;
    rect.y = y;
    const Tree::Row* r = owner_.row(index);
    Edges pad = padding();
    float left = rect.x + pad.left + (r ? static_cast<float>(r->depth) : 0) * indent_.outerWidth(0);
    float aw = arrow_.shown() ? arrow_.outerWidth(0) : 0;
    float ah = arrow_.shown() ? arrow_.outerHeight(0) : 0;
    arrow_.at(std::round(left), std::round(rect.y + (rect.height - ah) / 2), aw, ah);
    text_x_ = left + aw + (aw > 0 ? gap() : 0);
}

void TreeRow::paint(DrawList& list, const TextStyle& style) const {
    const TreeNode* node = owner_.nodeOf(index);
    if (!node) return;
    if (arrow_.shown()) arrow_.draw(list, style);
    if (hasFont(style) && !node->text.empty()) drawText(list, style, text_x_, textTop(*this, style), node->text, textColor(style, disabled));
}

void TreeRow::press(float x, float, int clicks, bool) {
    owner_.refresh();
    const Tree::Row* r = owner_.row(index);
    const TreeNode* node = owner_.nodeOf(index);
    if (!r || !node) return;
    bool on_arrow = arrow_.shown() && x >= arrow_.rect.x - 4 && x < arrow_.rect.x + arrow_.rect.width + 4;
    if (on_arrow && !node->children.empty()) {
        owner_.toggle(index);
        return;
    }
    owner_.choose(r->id);
    if (clicks >= 2) {
        owner_.toggle(index);
        owner_.openRow(index);
    }
}

Node* TreeRow::focusTarget() { return &owner_; }

class Table;

class ColumnGrip : public Part {
public:
    ColumnGrip(Table& owner, int column) : Part("handle", true), owner_(owner), column_(column) {}

    bool clickable() const override { return true; }

    Cursor defaultCursor() const override { return Cursor::ResizeX; }

    void press(float x, float y, int clicks, bool shift) override;

    void drag(float x, float y) override;

    Node* focusTarget() override;

private:
    Table& owner_;
    int column_;
    float start_x_ = 0;
    float start_w_ = 0;
};

class TableColumn : public Node {
public:
    TableColumn(Table& owner, int index, std::string title) : index(index), title(std::move(title)), owner_(owner), arrow_("arrow"), grip_(owner, index) { parts = {&arrow_, &grip_}; }

    const char* type() const override { return "tablecolumn"; }

    Edges defaultPadding() const override { return Edges{kTextPadY, 10, kTextPadY, 10}; }

    bool checked() const override;

    bool clickable() const override { return true; }

    void click() override;

    Node* focusTarget() override;

    void syncParts() override;

    void measure(const TextStyle& style) override {
        pickArrow();
        arrow_.prepare(style);
        grip_.prepare(style);
        style_ = style;
        Edges pad = padding();
        float tw = hasFont(style) ? textWidth(style, title) : kWidgetWidth;
        rect.width = tw + arrowSpace() + pad.left + pad.right;
        rect.height = (hasFont(style) ? textHeight(style) : kWidgetHeight - 2 * kTextPadY) + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Edges pad = padding();
        float tw = hasFont(style_) ? textWidth(style_, title) : 0;
        float room = std::max(0.f, rect.width - pad.left - pad.right);
        float aw = arrow_.shown() ? arrow_.outerWidth(0) : 0;
        float ah = arrow_.shown() ? arrow_.outerHeight(0) : 0;
        Edges am = arrow_.margins();
        float ax = rect.x + pad.left + std::min(tw + gap(), std::max(0.f, room - aw - am.right)) + am.left;
        arrow_.at(std::round(ax), std::round(rect.y + (rect.height - ah) / 2), aw, ah);
        float gw = grip_.shown() ? grip_.outerWidth(0) : 0;
        Edges gm = grip_.margins();
        grip_.at(std::round(rect.x + rect.width - gw), rect.y + gm.top, gw, std::max(0.f, rect.height - gm.top - gm.bottom));
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        Edges pad = padding();
        list.pushClip(rect.x, rect.y, rect.width, rect.height);
        if (hasFont(style) && !title.empty()) drawText(list, style, rect.x + pad.left, textTop(*this, style), title, textColor(style, disabled));
        if (sorted() && arrow_.shown()) arrow_.draw(list, style);
        list.popClip();
        if (grip_.shown() && index + 1 < columns()) grip_.draw(list, style);
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden || !rect.contains(x, y)) return nullptr;
        if (index + 1 < columns() && !grip_.disabled && x >= rect.x + rect.width - kGripReach) return &grip_;
        return this;
    }

    Node* gripHit(float x, float y) {
        if (index + 1 >= columns() || grip_.disabled || layout.hidden) return nullptr;
        return x >= rect.x + rect.width && x < rect.x + rect.width + kGripReach && y >= rect.y && y < rect.y + rect.height ? &grip_ : nullptr;
    }

    int index;
    std::string title;

private:
    static constexpr float kGripReach = 4;

    bool sorted() const;
    int columns() const;
    void pickArrow();
    float gap() const { return std::max(0.f, resolve(layout.column_gap, -1, 6)); }
    float arrowSpace() const { return arrow_.shown() ? arrow_.outerWidth(0) + gap() : 0; }

    Table& owner_;
    Part arrow_;
    ColumnGrip grip_;
    TextStyle style_;
};

class TableHead : public Node {
public:
    const char* type() const override { return "tablehead"; }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        Edges pad = padding();
        float tallest = 0;
        for (const NodePtr& child : children) tallest = std::max(tallest, child->natural_height);
        rect.width = 0;
        rect.height = tallest + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        list.pushClip(rect.x, rect.y, rect.width, rect.height);
        for (const NodePtr& child : children) child->draw(list, style);
        list.popClip();
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden || !rect.contains(x, y)) return nullptr;
        for (const NodePtr& child : children)
            if (Node* found = static_cast<TableColumn&>(*child).gripHit(x, y)) return found;
        for (const NodePtr& child : children)
            if (Node* found = child->hit(x, y)) return found;
        return this;
    }
};

class TableRow : public Node {
public:
    TableRow(Table& owner, int index) : index(index), owner_(owner) {}

    const char* type() const override { return "tablerow"; }

    bool checked() const override;

    Edges defaultPadding() const override { return Edges{kTextPadY, 0, kTextPadY, 0}; }

    void syncParts() override { refreshIcons(); }

    void measure(const TextStyle& style) override {
        refreshIcons();
        float tallest = 0;
        for (const NodePtr& icon : icons_)
            if (icon) {
                icon->prepare(style);
                tallest = std::max(tallest, icon->natural_height);
            }
        Edges pad = padding();
        rect.width = 0;
        rect.height = std::max(hasFont(style) ? textHeight(style) : kWidgetHeight - 2 * kTextPadY, tallest) + pad.top + pad.bottom;
    }

    void paint(DrawList& list, const TextStyle& style) const override;

    bool clickable() const override { return true; }

    void press(float x, float y, int clicks, bool shift) override;

    void click() override;

    void pressRight();

    Node* focusTarget() override;

    int index;

private:
    void refreshIcons();

    Table& owner_;
    std::vector<NodePtr> icons_;
    std::vector<std::string> sources_;
};

class Table : public Node {
public:
    using Rows = std::vector<std::vector<Cell>>;

    Table(int& value, std::vector<std::string> columns, Rows* rows, Rows own, int visible, std::function<void()> on_change, std::function<void()> on_open)
        : value_(value), own_(std::move(own)), rows_(rows ? rows : &own_), visible_(std::max(1, visible)), on_change_(std::move(on_change)), on_open_(std::move(on_open)), shown_(value) {
        auto head = std::make_unique<TableHead>();
        head_ = head.get();
        for (std::size_t i = 0; i < columns.size(); ++i) head->children.push_back(std::make_unique<TableColumn>(*this, static_cast<int>(i), std::move(columns[i])));
        children.push_back(std::move(head));
        widths_.assign(head_->children.size(), -1);
        x_.assign(head_->children.size(), 0);
        w_.assign(head_->children.size(), 0);
        parts = {&bar_.node()};
        if (rows) shown_rows_ = *rows;
        fit();
    }

    const char* type() const override { return "table"; }

    int count() const { return static_cast<int>(rows_->size()); }

    int columns() const { return static_cast<int>(head_->children.size()); }

    int value() const { return value_; }

    int sortColumn() const { return sort_; }

    bool descending() const { return descending_; }

    int dataAt(int position) const { return position >= 0 && position < static_cast<int>(order_.size()) ? order_[static_cast<std::size_t>(position)] : -1; }

    int positionOf(int data) const {
        for (std::size_t i = 0; i < order_.size(); ++i)
            if (order_[i] == data) return static_cast<int>(i);
        return -1;
    }

    const Cell& cellAt(int data, int column) const {
        static const Cell none;
        if (data < 0 || data >= count()) return none;
        const auto& row = (*rows_)[static_cast<std::size_t>(data)];
        return column >= 0 && column < static_cast<int>(row.size()) ? row[static_cast<std::size_t>(column)] : none;
    }

    const std::string& cell(int data, int column) const { return cellAt(data, column).text; }

    bool picked(int data) const {
        syncPick();
        return std::binary_search(selected_.begin(), selected_.end(), data);
    }

    std::vector<int> picks() const {
        syncPick();
        return selected_;
    }

    void pickRows(std::vector<int> rows) {
        syncPick();
        int current = rows.empty() ? -1 : rows.back();
        std::vector<int> valid;
        for (int r : rows)
            if (r >= 0 && r < count()) valid.push_back(r);
        if (current < 0 || current >= count()) current = valid.empty() ? -1 : valid.back();
        anchor_ = current;
        reveal_ = true;
        apply(std::move(valid), current, false);
    }

    void clickRow(int data, bool ctrl, bool shift) {
        if (data < 0 || data >= count()) return;
        if (!ctrl && !shift) {
            choose(data);
            return;
        }
        syncPick();
        std::vector<int> pick = ctrl ? selected_ : std::vector<int>{};
        int current = data;
        if (shift) {
            int from = anchor_ >= 0 && anchor_ < count() ? anchor_ : value_ >= 0 && value_ < count() ? value_ : data;
            int a = positionOf(from);
            int b = positionOf(data);
            if (a > b) std::swap(a, b);
            for (int p = a; p <= b; ++p) pick.push_back(dataAt(p));
            if (anchor_ < 0 || anchor_ >= count()) anchor_ = from;
        } else {
            anchor_ = data;
            auto at = std::lower_bound(pick.begin(), pick.end(), data);
            if (at != pick.end() && *at == data) {
                pick.erase(at);
                current = std::binary_search(pick.begin(), pick.end(), value_) ? value_ : pick.empty() ? -1 : pick.back();
            } else {
                pick.insert(at, data);
            }
        }
        reveal_ = true;
        apply(std::move(pick), current, true);
    }

    void pickAll() {
        syncPick();
        std::vector<int> pick;
        for (int i = 0; i < count(); ++i) pick.push_back(i);
        int current = value_ >= 0 && value_ < count() ? value_ : dataAt(0);
        if (anchor_ < 0 || anchor_ >= count()) anchor_ = current;
        apply(std::move(pick), current, true);
    }

    void defer(int data) { deferred_ = data; }

    void settle() {
        int data = deferred_;
        deferred_ = -1;
        if (data >= 0) choose(data);
    }

    void rightRow(int data) {
        if (data < 0 || data >= count() || picked(data)) return;
        choose(data);
    }

    float columnX(int c) const { return x_[static_cast<std::size_t>(c)]; }

    float columnWidth(int c) const { return w_[static_cast<std::size_t>(c)]; }

    const Node& column(int c) const { return *head_->children[static_cast<std::size_t>(c)]; }

    void choose(int data) {
        if (data < 0 || data >= count()) return;
        reveal_ = true;
        syncPick();
        anchor_ = data;
        if (data == value_ && selected_.size() == 1 && selected_[0] == data) return;
        apply({data}, data, true);
    }

    void openRow(int data) {
        if (data >= 0 && data < count() && on_open_) on_open_();
    }

    void sortBy(int c) {
        if (c == sort_)
            descending_ = !descending_;
        else {
            sort_ = c;
            descending_ = false;
        }
        sortRows();
        reveal_ = true;
    }

    float widthOf(int c) const { return w_[static_cast<std::size_t>(c)]; }

    void resize(int c, float width) {
        widths_[static_cast<std::size_t>(c)] = std::max(kMinColumn, std::round(width));
        if (c + 1 == columns() - 1) widths_[static_cast<std::size_t>(c + 1)] = -1;
    }

    void measure(const TextStyle& style) override {
        fit();
        Node::measure(style);
        bar_.prepare(style);
        style_ = style;
        Edges pad = padding();
        natural_.assign(static_cast<std::size_t>(columns()), 0);
        int sample = std::min(count(), kSampleRows);
        for (int c = 0; c < columns(); ++c) {
            float widest = column(c).natural_width;
            if (hasFont(style)) {
                Edges cp = column(c).padding();
                float icon_space = static_cast<float>(style.size) + 6;
                for (int r = 0; r < sample; ++r) {
                    const Cell& one = cellAt(r, c);
                    widest = std::max(widest, textWidth(style, one.text) + (one.icon.empty() ? 0 : icon_space) + cp.left + cp.right);
                }
            }
            natural_[static_cast<std::size_t>(c)] = std::max(kMinColumn, std::ceil(widest));
        }
        float total = 0;
        for (int c = 0; c < columns(); ++c) total += want(c);
        content_ = 0;
        for (std::size_t i = 1; i < children.size(); ++i)
            if (!children[i]->layout.hidden) content_ += children[i]->natural_height;
        row_ = children.size() > 1 ? children[1]->natural_height : (hasFont(style) ? textHeight(style) : kWidgetHeight - 2 * kTextPadY) + 2 * kTextPadY;
        rect.width = total + bar_.space() + pad.left + pad.right;
        rect.height = head_->natural_height + row_ * static_cast<float>(visible_) + pad.top + pad.bottom;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        Rect in = inner();
        Rect body = bodyRect();
        if (value_ != revealed_) {
            revealed_ = value_;
            reveal_ = true;
        }
        int at = positionOf(value_);
        if (reveal_ && at >= 0) {
            float top = rowTop(at);
            float h = children[static_cast<std::size_t>(at) + 1]->natural_height;
            if (top < offset_) offset_ = top;
            if (top + h > offset_ + body.height) offset_ = top + h - body.height;
        }
        reveal_ = false;
        clampOffset();
        float width = std::max(0.f, in.width - (overflows() ? bar_.space() : 0));
        float cx = in.x;
        for (int c = 0; c < columns(); ++c) {
            float w = c + 1 == columns() ? std::max(want(c), in.x + width - cx) : want(c);
            x_[static_cast<std::size_t>(c)] = cx;
            w_[static_cast<std::size_t>(c)] = w;
            head_->children[static_cast<std::size_t>(c)]->rect.width = w;
            cx += w;
        }
        head_->rect.width = in.width;
        head_->rect.height = head_->natural_height;
        head_->place(in.x, in.y);
        Edges hp = head_->padding();
        for (const NodePtr& col : head_->children) {
            col->rect.height = std::max(0.f, head_->rect.height - hp.top - hp.bottom);
            col->place(x_[static_cast<std::size_t>(static_cast<TableColumn&>(*col).index)], in.y + hp.top);
        }
        float cy = std::round(body.y - offset_);
        for (std::size_t i = 1; i < children.size(); ++i) {
            Node& row = *children[i];
            if (row.layout.hidden) continue;
            row.rect.width = width;
            row.rect.height = row.natural_height;
            row.place(in.x, cy);
            cy += row.rect.height;
        }
        bar_.place(trackRect(), body.height, content_, offset_);
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        Rect body = bodyRect();
        list.pushClip(body.x, body.y, body.width, body.height);
        for (std::size_t i = 1; i < children.size(); ++i) {
            const Node& row = *children[i];
            if (!row.layout.hidden && row.rect.y < body.y + body.height && row.rect.y + row.rect.height > body.y) row.draw(list, style);
        }
        if (overflows()) bar_.draw(list, style, true);
        list.popClip();
        Rect in = inner();
        list.pushClip(in.x, in.y, in.width, in.height);
        head_->draw(list, style);
        list.popClip();
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden || !rect.contains(x, y)) return nullptr;
        if (head_->rect.contains(x, y))
            if (Node* found = head_->hit(x, y)) return found;
        Rect body = bodyRect();
        if (!body.contains(x, y) || onBar(x)) return this;
        for (std::size_t i = 1; i < children.size(); ++i)
            if (Node* found = children[i]->hit(x, y)) return found;
        return this;
    }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    void press(float x, float y, int, bool) override {
        grabbing_ = overflows() && onBar(x) && bodyRect().contains(x, y);
        if (!grabbing_) return;
        Rect t = bar_.thumbOf(trackRect(), bodyRect().height, content_, offset_);
        grab_ = y >= t.y && y < t.y + t.height ? y - t.y : t.height / 2;
        drag(x, y);
    }

    void drag(float, float y) override {
        if (!grabbing_) return;
        Rect track = trackRect();
        Rect top = bar_.thumbOf(track, bodyRect().height, content_, 0);
        float room = bar_.thumbOf(track, bodyRect().height, content_, maxOffset()).y - top.y;
        if (room <= 0) return;
        offset_ = (y - grab_ - top.y) / room * maxOffset();
        clampOffset();
    }

    bool wheel(float x, float y, float amount) override {
        if (!rect.contains(x, y) || !overflows()) return false;
        float before = offset_;
        offset_ += amount;
        clampOffset();
        return offset_ != before;
    }

    bool key(const Event& e, Window&) override {
        if (!disabled && e.ctrl && !e.alt && !e.shift && e.key == Key::A && count() > 0) {
            resort();
            pickAll();
            return true;
        }
        if (disabled || e.ctrl || e.alt) return false;
        resort();
        int last = count() - 1;
        if (last < 0) return false;
        int at = positionOf(value_);
        bool none = at < 0;
        int page = std::max(1, static_cast<int>(bodyRect().height / std::max(1.f, row_)) - 1);
        switch (e.key) {
            case Key::Down: choose(dataAt(none ? 0 : std::min(last, at + 1))); return true;
            case Key::Up: choose(dataAt(none ? last : std::max(0, at - 1))); return true;
            case Key::Home: choose(dataAt(0)); return true;
            case Key::End: choose(dataAt(last)); return true;
            case Key::PageDown: choose(dataAt(none ? 0 : std::min(last, at + page))); return true;
            case Key::PageUp: choose(dataAt(none ? 0 : std::max(0, at - page))); return true;
            case Key::Enter:
                if (!none && !e.repeat) openRow(value_);
                return !none;
            default: break;
        }
        char letter = 0;
        if (e.key >= Key::A && e.key <= Key::Z) letter = static_cast<char>('a' + (static_cast<int>(e.key) - static_cast<int>(Key::A)));
        if (e.key >= Key::Num0 && e.key <= Key::Num9) letter = static_cast<char>('0' + (static_cast<int>(e.key) - static_cast<int>(Key::Num0)));
        if (!letter) return false;
        int key_column = sort_ >= 0 ? sort_ : 0;
        for (int k = 1; k <= count(); ++k) {
            int p = ((none ? -1 : at) + k) % count();
            const std::string& text = cell(dataAt(p), key_column);
            if (!text.empty() && std::tolower(static_cast<unsigned char>(text[0])) == letter) {
                choose(dataAt(p));
                break;
            }
        }
        return true;
    }

    bool changed() const override { return value_ != shown_ || picks() != shown_picks_ || offset_ != shown_offset_ || (rows_ != &own_ && *rows_ != shown_rows_) || Node::changed(); }

    void synced() override {
        shown_ = value_;
        shown_picks_ = picks();
        shown_offset_ = offset_;
        if (rows_ != &own_ && *rows_ != shown_rows_) shown_rows_ = *rows_;
        Node::synced();
    }

private:
    static constexpr float kMinColumn = 40;
    static constexpr int kSampleRows = 200;

    void syncPick() const {
        int n = count();
        if (value_ != known_) {
            known_ = value_;
            selected_.clear();
            if (value_ >= 0 && value_ < n) selected_.push_back(value_);
            anchor_ = value_;
            return;
        }
        while (!selected_.empty() && selected_.back() >= n) selected_.pop_back();
    }

    void apply(std::vector<int> pick, int current, bool notify) {
        std::sort(pick.begin(), pick.end());
        pick.erase(std::unique(pick.begin(), pick.end()), pick.end());
        bool same = pick == selected_ && current == value_;
        selected_ = std::move(pick);
        value_ = current;
        known_ = current;
        revealed_ = current;
        if (!same && notify && on_change_) on_change_();
    }

    float want(int c) const {
        float fixed = widths_[static_cast<std::size_t>(c)];
        return fixed > 0 ? fixed : natural_[static_cast<std::size_t>(c)];
    }

    Rect inner() const {
        Edges pad = padding();
        return Rect{rect.x + pad.left, rect.y + pad.top, std::max(0.f, rect.width - pad.left - pad.right), std::max(0.f, rect.height - pad.top - pad.bottom)};
    }

    Rect bodyRect() const {
        Rect in = inner();
        float head = head_->layout.hidden ? 0 : head_->rect.height;
        return Rect{in.x, in.y + head, in.width, std::max(0.f, in.height - head)};
    }

    float barLeft() const {
        Rect body = bodyRect();
        return body.x + body.width - bar_.margins().right - bar_.width();
    }

    bool onBar(float x) const { return overflows() && bar_.shown() && x >= barLeft() - bar_.margins().left; }

    Rect trackRect() const {
        Rect body = bodyRect();
        return Rect{barLeft(), body.y, bar_.width(), body.height};
    }

    float rowTop(int position) const {
        float top = 0;
        for (int i = 0; i < position; ++i)
            if (!children[static_cast<std::size_t>(i) + 1]->layout.hidden) top += children[static_cast<std::size_t>(i) + 1]->natural_height;
        return top;
    }

    bool overflows() const { return content_ > bodyRect().height + 0.01f; }

    float maxOffset() const { return overflows() ? content_ - bodyRect().height : 0; }

    void clampOffset() { offset_ = std::clamp(offset_, 0.f, maxOffset()); }

    static bool number(const std::string& s, double& out) {
        if (s.empty()) return false;
        auto [end, error] = std::from_chars(s.data(), s.data() + s.size(), out);
        return error == std::errc() && end == s.data() + s.size();
    }

    void sortRows() {
        order_.resize(rows_->size());
        for (std::size_t i = 0; i < order_.size(); ++i) order_[i] = static_cast<int>(i);
        if (sort_ < 0) return;
        std::stable_sort(order_.begin(), order_.end(), [&](int a, int b) {
            const std::string& x = cell(descending_ ? b : a, sort_);
            const std::string& y = cell(descending_ ? a : b, sort_);
            double nx = 0;
            double ny = 0;
            if (number(x, nx) && number(y, ny)) return nx < ny;
            return x < y;
        });
    }

    void resort() {
        if (order_.size() == rows_->size() && sorted_from_ == *rows_) return;
        sortRows();
        sorted_from_ = *rows_;
    }

    void fit() {
        resort();
        std::size_t want_rows = rows_->size() + 1;
        while (children.size() > want_rows) {
            children.back()->hovered = false;
            spare_.push_back(std::move(children.back()));
            children.pop_back();
        }
        while (children.size() < want_rows) {
            NodePtr row;
            if (spare_.empty()) {
                row = std::make_unique<TableRow>(*this, 0);
            } else {
                row = std::move(spare_.back());
                spare_.pop_back();
            }
            static_cast<TableRow&>(*row).index = static_cast<int>(children.size()) - 1;
            children.push_back(std::move(row));
        }
    }

    int& value_;
    Rows own_;
    Rows* rows_;
    int visible_;
    std::function<void()> on_change_;
    std::function<void()> on_open_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    bool addOnOpen(std::function<void()> f) override {
        chain(on_open_, std::move(f));
        return true;
    }
    Rows shown_rows_;
    Rows sorted_from_;
    mutable std::vector<int> selected_;
    mutable int known_ = -2;
    mutable int anchor_ = -1;
    int deferred_ = -1;
    std::vector<int> shown_picks_;
    std::vector<int> order_;
    std::vector<NodePtr> spare_;
    TableHead* head_ = nullptr;
    std::vector<float> widths_;
    std::vector<float> natural_;
    std::vector<float> x_;
    std::vector<float> w_;
    ScrollBar bar_;
    TextStyle style_;
    float content_ = 0;
    float offset_ = 0;
    float shown_offset_ = 0;
    float row_ = 0;
    float grab_ = 0;
    int sort_ = -1;
    bool descending_ = false;
    int shown_;
    int revealed_ = -2;
    bool reveal_ = false;
    bool grabbing_ = false;
};

void ColumnGrip::press(float x, float, int, bool) {
    start_x_ = x;
    start_w_ = owner_.widthOf(column_);
}

void ColumnGrip::drag(float x, float) {
    if (!disabled) owner_.resize(column_, start_w_ + x - start_x_);
}

Node* ColumnGrip::focusTarget() { return &owner_; }

bool TableColumn::checked() const { return owner_.sortColumn() == index; }

bool TableColumn::sorted() const { return owner_.sortColumn() == index; }

int TableColumn::columns() const { return owner_.columns(); }

void TableColumn::click() { owner_.sortBy(index); }

Node* TableColumn::focusTarget() { return &owner_; }

void TableColumn::syncParts() { grip_.disabled = disabled; }

void TableColumn::pickArrow() {
    if (!arrow_.look.mark_shape) arrow_.look.mark_shape = owner_.descending() ? MarkShape::ChevronDown : MarkShape::ChevronUp;
}

bool TableRow::checked() const { return owner_.picked(owner_.dataAt(index)); }

void TableRow::refreshIcons() {
    int data = owner_.dataAt(index);
    std::size_t columns = static_cast<std::size_t>(std::max(0, owner_.columns()));
    icons_.resize(columns);
    sources_.resize(columns);
    bool moved = false;
    for (std::size_t c = 0; c < columns; ++c) {
        const std::string& source = owner_.cellAt(data, static_cast<int>(c)).icon;
        if (source == sources_[c]) continue;
        sources_[c] = source;
        icons_[c] = source.empty() ? nullptr : icon(source);
        moved = true;
    }
    if (!moved) return;
    parts.clear();
    for (const NodePtr& icon : icons_)
        if (icon) parts.push_back(icon.get());
}

void TableRow::paint(DrawList& list, const TextStyle& style) const {
    int data = owner_.dataAt(index);
    Color ink = textColor(style, disabled);
    float y = hasFont(style) ? textTop(*this, style) : 0;
    Edges pad = padding();
    for (int c = 0; c < owner_.columns(); ++c) {
        const std::string& text = owner_.cell(data, c);
        Node* icon = static_cast<std::size_t>(c) < icons_.size() ? icons_[static_cast<std::size_t>(c)].get() : nullptr;
        if (text.empty() && !icon) continue;
        Edges cp = owner_.column(c).padding();
        float x = owner_.columnX(c);
        float w = owner_.columnWidth(c);
        list.pushClip(x, rect.y, std::max(0.f, w - cp.right / 2), rect.height);
        float left = x + cp.left;
        if (icon) {
            icon->rect.width = icon->natural_width;
            icon->rect.height = icon->natural_height;
            icon->rect.x = std::round(left);
            icon->rect.y = std::round(rect.y + pad.top + (rect.height - pad.top - pad.bottom - icon->rect.height) / 2);
            icon->draw(list, style);
            left += icon->rect.width + iconGap(*this);
        }
        if (hasFont(style) && !text.empty()) drawText(list, style, left, y, text, ink);
        list.popClip();
    }
}

void TableRow::press(float, float, int clicks, bool shift) {
    int data = owner_.dataAt(index);
    owner_.defer(-1);
    if (!press_ctrl && !shift && clicks < 2 && owner_.picked(data) && owner_.picks().size() > 1) {
        owner_.defer(data);
        return;
    }
    owner_.clickRow(data, press_ctrl, shift);
    if (clicks >= 2 && !press_ctrl && !shift) owner_.openRow(data);
}

void TableRow::click() { owner_.settle(); }

void TableRow::pressRight() { owner_.rightRow(owner_.dataAt(index)); }

Node* TableRow::focusTarget() { return &owner_; }

class DialogBox;

class DialogClose : public Part {
public:
    explicit DialogClose(DialogBox& owner) : Part("close"), owner_(owner) {}

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    void click() override;

    bool key(const Event& e, Window&) override {
        if (disabled || e.ctrl || e.alt || (e.key != Key::Space && e.key != Key::Enter)) return false;
        if (!e.repeat) click();
        return true;
    }

private:
    DialogBox& owner_;
};

class DialogBox : public Node {
public:
    DialogBox(bool& open, std::vector<LabelPart> title, NodePtr content, std::function<void()> on_close)
        : open_(open), title_parts_(std::move(title)), on_close_(std::move(on_close)), backdrop_("backdrop"), title_("title", false, Part::Kind::Text), close_(*this), body_("body") {
        if (content) addChild(*this, std::move(content));
        parts = {&backdrop_, &title_, &close_, &body_};
        shown_open_ = open;
        shown_title_ = titleText();
    }

    const char* type() const override { return floating_ ? "floating" : "dialog"; }

    void makeFloating() { floating_ = true; }

    bool floating() const { return floating_; }

    void setModal(bool modal) { modal_ = modal; }

    bool modal() const { return !floating_ || modal_; }

    void setAnchor(std::string name, std::string corner) {
        anchor_ = std::move(name);
        corner_ = std::move(corner);
    }

    const std::string& anchor() const { return anchor_; }

    const std::string& corner() const { return corner_; }

    void setAnchorRect(const Rect& rect) { anchor_rect_ = rect; }

    bool isOpen() const { return open_ && isEnabled(); }

    void dismiss() {
        if (request_) {
            std::function<void()> ask = request_;
            ask();
            return;
        }
        open_ = false;
    }

    bool addOnClose(std::function<void()> f) override {
        chain(request_, std::move(f));
        return true;
    }

    void setOpen(bool open) { open_ = open; }

    bool flag() const { return open_; }

    void closed() {
        if (on_close_) on_close_();
    }

    Node* closeButton() { return !floating_ && close_.shown() && !close_.disabled ? &close_ : nullptr; }

    bool owns(const Node* target) const {
        if (target == &close_) return !floating_ && close_.shown();
        for (const NodePtr& child : children)
            if (reachable(*child, target)) return true;
        return false;
    }

    void paintBox(DrawList&, const TextStyle&) const override {}

    Node* hit(float, float) override { return nullptr; }

    bool reveal(const Node*) override { return false; }

    bool revealInside(const Node* target) {
        for (const NodePtr& child : children)
            if (child->reveal(target)) return true;
        return false;
    }

    void measure(const TextStyle& style) override {
        style_ = style;
        Node::measure(style);
        title_.text = titleText();
        backdrop_.prepare(style);
        title_.prepare(style);
        close_.prepare(style);
        body_.prepare(style);
        rect.width = 0;
        rect.height = 0;
        layout.hidden = true;
    }

    void place(float, float) override {}

    void layoutLayer(const Rect& area) {
        if (modal())
            backdrop_.at(area.x, area.y, area.width, area.height);
        else
            backdrop_.at(0, 0, 0, 0);
        Edges pad = padding();
        Node* body = content();
        Edges tm = title_.margins();
        Edges cm = close_.margins();
        Edges bm = body_.margins();
        Edges bp = body_.padding();
        bool titled = !floating_ && title_.shown();
        bool closable = !floating_ && close_.shown();
        float title_w = titled ? title_.outerWidth(title_.textWidth(style_)) : 0;
        float title_h = titled ? title_.outerHeight(title_.textHeight(style_)) : 0;
        float close_w = closable ? close_.outerWidth(0) : 0;
        float close_h = closable ? close_.outerHeight(0) : 0;
        float row_w = (titled ? title_w + tm.left + tm.right : 0) + (closable ? close_w + cm.left + cm.right : 0);
        float row_h = std::max(titled ? title_h + tm.top + tm.bottom : 0, closable ? close_h + cm.top + cm.bottom : 0);
        float natural = body ? body->resolve(body->layout.width, -1, body->natural_width) : 0;
        float wide = std::max(row_w, body_.outerWidth(natural + bp.left + bp.right - bp.left - bp.right) + bm.left + bm.right);
        float width = resolve(layout.width, area.width, wide + pad.left + pad.right);
        width = std::max(resolve(layout.min_width, area.width, 0), std::min(width, resolve(layout.max_width, area.width, kHugeSize)));
        float inside = std::max(0.f, width - pad.left - pad.right);
        float body_w = std::max(0.f, inside - bm.left - bm.right);
        float content_w = std::max(0.f, body_w - bp.left - bp.right);
        float child_w = body ? body->resolve(body->layout.width, content_w, body->stretches() ? content_w : std::min(content_w, body->natural_width)) : 0;
        float content_h = body ? body->heightFor(child_w) : 0;
        float tall = row_h + body_.outerHeight(content_h) + bm.top + bm.bottom + pad.top + pad.bottom;
        float height = resolve(layout.height, area.height, tall);
        height = std::max(resolve(layout.min_height, area.height, 0), std::min(height, resolve(layout.max_height, area.height, kHugeSize)));
        rect = Rect{std::round(area.x + std::max(0.f, (area.width - width) / 2)), std::round(area.y + std::max(0.f, (area.height - height) / 2)), width, height};
        if (floating_) {
            const Rect& a = anchor_rect_;
            auto margin = [&](int i) { return resolve(layout.margin[i], a.width, 0); };
            bool right = corner_.find("right") != std::string::npos;
            bool bottom = corner_.find("bottom") != std::string::npos;
            rect.x = std::round(right ? a.x + a.width - width - margin(1) : a.x + margin(3));
            rect.y = std::round(bottom ? a.y + a.height - height - margin(2) : a.y + margin(0));
        }
        float top = rect.y + pad.top;
        float left = rect.x + pad.left;
        float right = rect.x + rect.width - pad.right;
        if (closable) close_.at(std::round(right - cm.right - close_w), std::round(top + cm.top + (row_h - cm.top - cm.bottom - close_h) / 2), close_w, close_h);
        if (titled) {
            float room = std::max(0.f, right - left - tm.left - tm.right - (closable ? close_w + cm.left + cm.right : 0));
            title_.at(std::round(left + tm.left), std::round(top + tm.top + (row_h - tm.top - tm.bottom - title_h) / 2), std::min(title_w, room), title_h);
        }
        float by = top + row_h + bm.top;
        float bh = std::max(0.f, rect.y + rect.height - pad.bottom - bm.bottom - by);
        body_.at(left + bm.left, std::round(by), body_w, bh);
        if (!body) return;
        Rect in = body_.inner();
        body->rect.width = child_w;
        body->rect.height = body->stretches() ? std::max(content_h, in.height) : content_h;
        body->place(std::round(in.x), std::round(in.y));
    }

    void paintLayer(DrawList& list, const TextStyle& start) const {
        TextStyle own = style_;
        own.animation = start.animation;
        if (modal()) backdrop_.draw(list, own);
        Node::paintBox(list, own);
        if (!floating_) {
            title_.draw(list, own);
            close_.draw(list, own);
        }
        body_.draw(list, own);
        if (Node* body = content()) body->draw(list, own);
    }

    Node* hitLayer(float x, float y) {
        if (!rect.contains(x, y)) return nullptr;
        if (!floating_ && close_.shown() && !close_.disabled && close_.rect.contains(x, y)) return &close_;
        if (Node* body = content())
            if (Node* found = body->hit(x, y)) return found;
        return nullptr;
    }

    bool wheelLayer(float x, float y, float amount) {
        Node* body = content();
        return body && rect.contains(x, y) && body->wheel(x, y, amount);
    }

    void syncParts() override { close_.disabled = disabled; }

    bool changed() const override { return open_ != shown_open_ || (open_ && (titleText() != shown_title_ || Node::changed())); }

    void synced() override {
        shown_open_ = open_;
        shown_title_ = titleText();
        Node::synced();
    }

private:
    static constexpr float kHugeSize = 1e9f;

    Node* content() const { return children.empty() || children.front()->layout.hidden ? nullptr : children.front().get(); }

    std::string titleText() const {
        std::string line;
        for (const LabelPart& part : title_parts_) line += part();
        return line;
    }

    bool& open_;
    std::vector<LabelPart> title_parts_;
    std::function<void()> on_close_;
    std::function<void()> request_;
    Part backdrop_;
    Part title_;
    DialogClose close_;
    Part body_;
    TextStyle style_;
    bool shown_open_ = false;
    std::string shown_title_;
    bool floating_ = false;
    bool modal_ = false;
    std::string anchor_;
    std::string corner_ = "top right";
    Rect anchor_rect_;
};

void DialogClose::click() { owner_.dismiss(); }


class TipBox : public Node {
public:
    const char* type() const override { return "tooltip"; }

    void measure(const TextStyle& style) override {
        style_ = style;
        lines_.clear();
        Edges pad = padding();
        if (!hasFont(style) || text.empty()) {
            rect.width = 0;
            rect.height = 0;
            return;
        }
        float most = resolve(layout.max_width, -1, 1e9f) - pad.left - pad.right;
        lines_ = wrapLines(style, text, std::max(1.f, most));
        float widest = 0;
        for (const TextLine& line : lines_) widest = std::max(widest, line.width);
        rect.width = resolve(layout.width, -1, widest + pad.left + pad.right);
        rect.height = resolve(layout.height, -1, lineStep(style) * static_cast<float>(lines_.size()) + pad.top + pad.bottom);
        rect.width = std::max(resolve(layout.min_width, -1, 0), rect.width);
        rect.height = std::max(resolve(layout.min_height, -1, 0), rect.height);
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        Edges pad = padding();
        float step = lineStep(style);
        float y = rect.y + pad.top + (step - textHeight(style)) / 2;
        for (const TextLine& line : lines_) {
            float room = std::max(0.f, rect.width - pad.left - pad.right - line.width);
            if (!line.text.empty()) drawText(list, style, rect.x + pad.left + room * alignFactor(style.align), y, line.text, textColor(style, false));
            y += step;
        }
    }

    bool empty() const { return lines_.empty(); }

    std::string text;

private:
    TextStyle style_;
    std::vector<TextLine> lines_;
};

class ToastBox : public TipBox {
public:
    const char* type() const override { return "toast"; }

    bool clickable() const override { return true; }

    void click() override { gone = true; }

    Node* hit(float x, float y) override { return rect.contains(x, y) ? this : nullptr; }

    double due = 0;
    bool gone = false;
};

class ToastLayer : public Node {
public:
    const char* type() const override { return "toasts"; }

    Node* hit(float x, float y) override {
        for (auto it = children.rbegin(); it != children.rend(); ++it)
            if (Node* found = (*it)->hit(x, y)) return found;
        return nullptr;
    }
};

class Wrapper : public Node {
public:
    explicit Wrapper(NodePtr widget) {
        if (widget) addChild(*this, std::move(widget));
    }

    Node* widget() const { return children.empty() ? nullptr : children.front().get(); }

    void setPaneMin(float first, float second) override {
        if (Node* child = widget()) child->setPaneMin(first, second);
    }

    void setCollapsible(Pane pane, bool* collapsed) override {
        if (Node* child = widget()) child->setCollapsible(pane, collapsed);
    }

    void setClosable(std::function<void()> on_close) override {
        if (Node* child = widget()) child->setClosable(std::move(on_close));
    }

    bool addOnClick(std::function<void()> f) override {
        Node* child = widget();
        return child && child->addOnClick(std::move(f));
    }

    bool addOnChange(std::function<void()> f) override {
        Node* child = widget();
        return child && child->addOnChange(std::move(f));
    }

    bool addOnSubmit(std::function<void()> f) override {
        Node* child = widget();
        return child && child->addOnSubmit(std::move(f));
    }

    bool addOnOpen(std::function<void()> f) override {
        Node* child = widget();
        return child && child->addOnOpen(std::move(f));
    }

    void setShortcut(const std::string& keys) override {
        if (Node* child = widget()) child->setShortcut(keys);
    }

    void setDirty(bool* flag) override {
        if (Node* child = widget()) child->setDirty(flag);
    }

    void setIcon(NodePtr icon) override {
        if (Node* child = widget()) child->setIcon(std::move(icon));
    }

    bool stretches() const override { return widget() && widget()->stretches(); }

    bool shrinks(bool vertical) const override { return widget() && widget()->shrinks(vertical); }

    bool fitsParent() const override { return widget() && widget()->fitsParent(); }

    float narrowWidth(bool broken) const override { return widget() ? (broken ? widget()->broken_width : widget()->narrow_width) : 0; }

    float heightFor(float width) override { return widget() ? widget()->heightFor(width) : 0; }

    void measure(const TextStyle& style) override {
        Node::measure(style);
        Node* child = widget();
        bool shown = child && !child->layout.hidden;
        rect.width = shown ? child->natural_width : 0;
        rect.height = shown ? child->natural_height : 0;
        if (child) layout = child->layout;
    }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        if (Node* child = widget()) {
            child->rect.width = rect.width;
            child->rect.height = rect.height;
            child->place(x, y);
        }
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (Node* child = widget()) child->draw(list, style);
    }

    Node* hit(float x, float y) override {
        Node* child = widget();
        return isEnabled() && !layout.hidden && child ? child->hit(x, y) : nullptr;
    }

    void layoutOverlay(const TextStyle& style, const Size& viewport) override {
        if (Node* child = widget()) child->layoutOverlay(style, viewport);
    }

    void paintOverlay(DrawList& list, const TextStyle& style) const override {
        if (Node* child = widget()) child->paintOverlay(list, styled(style));
    }

    Node* hitOverlay(float x, float y) override { return widget() ? widget()->hitOverlay(x, y) : nullptr; }

    bool overlayContains(float x, float y) const override { return widget() && widget()->overlayContains(x, y); }

    bool hasOpenPopup() const override { return widget() && widget()->hasOpenPopup(); }
};

class Tooltip : public Wrapper {
public:
    Tooltip(std::vector<LabelPart> parts, NodePtr widget) : Wrapper(std::move(widget)), parts_(std::move(parts)), shown_(text()) {}

    const char* type() const override { return "tooltip"; }

    void syncParts() override {
        box_.layout = layout;
        box_.look = look;
        layout = Layout{};
        look = Look{};
    }

    void measure(const TextStyle& style) override {
        Wrapper::measure(style);
        style_ = style;
        box_.text = text();
        box_.prepare(style);
    }

    float delay() const { return box_.look.show_delay.value_or(500); }

    bool hasTip() const { return !box_.layout.hidden && !box_.empty(); }

    void layoutTip(const Size& view) {
        float w = box_.rect.width;
        float h = box_.rect.height;
        float vw = static_cast<float>(view.width);
        float vh = static_cast<float>(view.height);
        float x = rect.x + (rect.width - w) / 2;
        float y = rect.y + rect.height + kTipGap;
        if (y + h > vh && rect.y - kTipGap - h >= 0) y = rect.y - kTipGap - h;
        x = std::max(0.f, std::min(x, vw - w));
        box_.rect.x = std::round(x);
        box_.rect.y = std::round(y);
    }

    void paintTip(DrawList& list, const TextStyle& start) const {
        TextStyle own = style_;
        own.animation = start.animation;
        box_.draw(list, own);
    }

    const Rect& tipRect() const { return box_.rect; }

    bool changed() const override { return text() != shown_ || Node::changed(); }

    void synced() override {
        shown_ = text();
        Node::synced();
    }

private:
    static constexpr float kTipGap = 4;

    std::string text() const {
        std::string line;
        for (const LabelPart& part : parts_) line += part();
        return line;
    }

    std::vector<LabelPart> parts_;
    std::string shown_;
    TipBox box_;
    TextStyle style_;
};

bool present(const Node& node, const Node* target) {
    if (node.layout.hidden) return false;
    if (&node == target) return true;
    for (const NodePtr& child : node.children)
        if (present(*child, target)) return true;
    return false;
}


class ContextMenu : public Wrapper {
public:
    explicit ContextMenu(std::string target_id) : Wrapper(nullptr), target(std::move(target_id)) {
        NodePtr placeholder(new Node());
        placeholder->layout.hidden = true;
        children.push_back(std::move(placeholder));
        auto menu = std::make_unique<Menu>(std::string());
        menu->context = true;
        menu_ = menu.get();
        addChild(*this, std::move(menu));
    }

    std::string target;

    void adopt(NodePtr widget) {
        for (std::size_t i = 2; i < children.size(); ++i) addChild(*menu_, std::move(children[i]));
        children.resize(2);
        children[0] = std::move(widget);
        target.clear();
    }

    ContextMenu(NodePtr widget, std::vector<NodePtr> entries) : Wrapper(std::move(widget)) {
        auto menu = std::make_unique<Menu>(std::string());
        menu->context = true;
        menu_ = menu.get();
        for (NodePtr& entry : entries) addChild(*menu, std::move(entry));
        addChild(*this, std::move(menu));
    }

    const char* type() const override { return "contextmenu"; }

    void syncParts() override {
        layout = Layout{};
        look = Look{};
    }

    Menu* menu() const { return menu_; }

    bool addOnOpen(std::function<void()> f) override { return menu_->addOnOpen(std::move(f)); }

    void openAt(float x, float y) {
        anchor_x_ = std::round(x);
        anchor_y_ = std::round(y);
        menu_->openPopup();
        open = true;
    }

    bool opensPopup() const override { return true; }

    void layoutOverlay(const TextStyle& style, const Size& viewport) override {
        menu_->rect = Rect{anchor_x_, anchor_y_, 0, 0};
        Node::layoutOverlay(style, viewport);
    }

    void paintOverlay(DrawList& list, const TextStyle& style) const override { Node::paintOverlay(list, style); }

    Node* hitOverlay(float x, float y) override { return open ? menu_->hitOverlay(x, y) : Wrapper::hitOverlay(x, y); }

    bool overlayContains(float x, float y) const override { return open ? menu_->overlayContains(x, y) : Wrapper::overlayContains(x, y); }

    bool hasOpenPopup() const override { return open || Wrapper::hasOpenPopup(); }

    void closePopups() override {
        open = false;
        Node::closePopups();
    }

private:
    Menu* menu_ = nullptr;
    float anchor_x_ = 0;
    float anchor_y_ = 0;
};

Node* findWrapper(Node& node, float x, float y, bool tips) {
    if (node.layout.hidden || (!tips && !node.isEnabled())) return nullptr;
    bool kind = tips ? dynamic_cast<Tooltip*>(&node) != nullptr : dynamic_cast<ContextMenu*>(&node) != nullptr;
    Node* found = kind && node.rect.contains(x, y) ? &node : nullptr;
    if (node.shows(x, y))
        for (auto it = node.children.rbegin(); it != node.children.rend(); ++it)
            if (Node* deeper = findWrapper(**it, x, y, tips)) return deeper;
    return found;
}

Node* wrapperOwning(Node& node, const Node* target, bool tips) {
    for (const NodePtr& child : node.children)
        if (owns(*child, target)) {
            if (Node* deeper = wrapperOwning(*child, target, tips)) return deeper;
            break;
        }
    bool kind = tips ? dynamic_cast<Tooltip*>(&node) != nullptr : dynamic_cast<ContextMenu*>(&node) != nullptr;
    return kind && owns(node, target) ? &node : nullptr;
}

void applyVisible(Node& node) {
    if (node.visible_when) {
        node.shown_visible = node.visible_when();
        if (!node.shown_visible) node.layout.hidden = true;
    }
    for (const NodePtr& child : node.children) applyVisible(*child);
}

void collectDialogs(Node& node, std::vector<Node*>& out, bool blocked) {
    auto* dialog = dynamic_cast<DialogBox*>(&node);
    if (dialog && !blocked) out.push_back(dialog);
    bool inner = blocked || (dialog && !dialog->isOpen());
    for (const NodePtr& child : node.children) collectDialogs(*child, out, inner);
}

class RadioGroup : public Box {
public:
    RadioGroup() : Box("radiogroup", false) {}

    void build() {
        children.clear();
        for (std::size_t i = 0; i < items.size(); ++i) {
            children.push_back(std::make_unique<Radio>(items[i], value, static_cast<int>(i), nullptr));
            if (on_change_) children.back()->addOnChange([this] { on_change_(); });
        }
        built_ = items;
    }

    bool stale() const { return built_ != items; }

    bool addOnChange(std::function<void()> f) override {
        bool first = !on_change_;
        chain(on_change_, std::move(f));
        if (first)
            for (const NodePtr& child : children) child->addOnChange([this] { on_change_(); });
        return true;
    }

    int value = 0;
    std::vector<std::string> items;

private:
    std::vector<std::string> built_;
    std::function<void()> on_change_;
};

class SideBar;

class SideButton : public Button {
public:
    SideButton(SideBar& owner, int index, NodePtr icon, std::string text);

    bool checked() const override;

    void click() override;

    bool key(const Event& e, Window& window) override;

    Node* focusTarget() override { return std::exchange(target_, nullptr); }

private:
    SideBar& owner_;
    int index_;
    Node* target_ = nullptr;
};

class SideBar : public Box {
public:
    SideBar() : Box("sidebar", false) {}

    void build() {
        children.clear();
        for (std::size_t i = 0; i < items.size(); ++i) children.push_back(std::make_unique<SideButton>(*this, static_cast<int>(i), items[i].icon.empty() ? NodePtr{} : icon(items[i].icon), items[i].label));
        built_ = items.size();
    }

    void choose(int index) {
        if (index < 0 || index >= static_cast<int>(children.size()) || index == value) return;
        value = index;
        if (on_change_) on_change_();
    }

    Node* move(int from, int direction) {
        int next = from + direction;
        if (next < 0 || next >= static_cast<int>(children.size())) return nullptr;
        choose(next);
        return children[static_cast<std::size_t>(next)].get();
    }

    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }

    bool changed() const override { return value != shown_ || Box::changed(); }

    void synced() override {
        shown_ = value;
        Box::synced();
    }

    int value = 0;
    std::vector<SidebarItem> items;

private:
    std::size_t built_ = 0;
    int shown_ = -1;
    std::function<void()> on_change_;
};

SideButton::SideButton(SideBar& owner, int index, NodePtr icon, std::string text) : Button(std::move(icon), {[text] { return text; }}, nullptr), owner_(owner), index_(index) {}

bool SideButton::checked() const { return owner_.value == index_; }

void SideButton::click() { owner_.choose(index_); }

bool SideButton::key(const Event& e, Window& window) {
    if (!disabled && !e.ctrl && !e.alt && (e.key == Key::Up || e.key == Key::Down)) {
        target_ = owner_.move(index_, e.key == Key::Up ? -1 : 1);
        return true;
    }
    return Button::key(e, window);
}

Node* parentOf(Node& node, const Node* target, std::size_t& slot) {
    for (std::size_t i = 0; i < node.children.size(); ++i) {
        if (node.children[i].get() == target) {
            slot = i;
            return &node;
        }
        if (Node* found = parentOf(*node.children[i], target, slot)) return found;
    }
    return nullptr;
}

void collectContexts(Node& node, std::vector<ContextMenu*>& out) {
    if (auto* context = dynamic_cast<ContextMenu*>(&node); context && !context->target.empty()) out.push_back(context);
    for (const NodePtr& child : node.children) collectContexts(*child, out);
}

Node* firstOfType(Node& node, std::string_view kind) {
    if (node.type() == kind) return &node;
    for (const NodePtr& child : node.children)
        if (Node* found = firstOfType(*child, kind)) return found;
    return nullptr;
}

}  // namespace

Node::Node() { bumpTree(); }

Node::~Node() {
    bumpTree();
    if (std::shared_ptr<Link> held = link.lock()) held->node = nullptr;
}

std::shared_ptr<Link> detail::linkTo(Node* node) {
    if (!node) return nullptr;
    if (std::shared_ptr<Link> held = node->link.lock()) return held;
    auto held = std::make_shared<Link>();
    held->node = node;
    node->link = held;
    return held;
}

void Node::updateEnabled(bool parent_enabled) {
    shown_enabled = isEnabled();
    disabled = !parent_enabled || !shown_enabled;
    for (const NodePtr& child : children) child->updateEnabled(!disabled);
}

bool Node::needsPaint() const { return shown_enabled != isEnabled() || visibilityChanged() || changed(); }

const char* Node::type() const { return ""; }

const char* Node::alias() const { return ""; }

void Node::syncParts() {}

bool Node::checked() const { return false; }

bool Node::expanded() const { return false; }

bool Node::collapsed() const { return false; }

bool Node::shades() const { return false; }

Cursor Node::defaultCursor() const { return Cursor::Default; }

bool Node::shows(float, float) const { return true; }

GradientPtr Node::gradient() const {
    if (!look.gradient || !shades() || look.background_state || disabled || !(pressed || hovered || open)) return look.gradient;
    Gradient changed = *look.gradient;
    for (GradientStop& stop : changed.stops) stop.color = shaded(*this, stop.color);
    return std::make_shared<const Gradient>(std::move(changed));
}

bool Node::stretches() const { return false; }

bool Node::shrinks(bool) const { return false; }

bool Node::fitsParent() const { return false; }

Edges Node::defaultPadding() const { return Edges{}; }

float Node::heightFor(float) { return natural_height; }

float Node::narrowWidth(bool) const { return natural_width; }

float Node::resolve(const Length& length, float parent, float fallback) const {
    switch (length.unit) {
        case Length::Unit::Px: return length.value;
        case Length::Unit::Em: return length.value * font_size;
        case Length::Unit::Percent: return parent >= 0 ? parent * length.value / 100 : fallback;
        default: return fallback;
    }
}

Edges Node::defaultBorder() const { return Edges{}; }

Color Node::defaultBorderColor(const TextStyle& style) const { return textColor(style, disabled); }

std::optional<Color> Node::background(const TextStyle&) const { return look.background; }

Edges Node::borderOr(const Edges& fallback) const {
    auto side = [&](int i, float other) {
        float v = resolve(look.border_width[i], -1, other);
        return v > 0 ? std::max(1.f, std::round(v)) : 0;
    };
    return Edges{side(0, fallback.top), side(1, fallback.right), side(2, fallback.bottom), side(3, fallback.left)};
}

Edges Node::border() const { return borderOr(defaultBorder()); }

Edges Node::padding() const {
    Edges d = defaultPadding();
    Edges own = defaultBorder();
    Edges b = border();
    auto side = [&](int i, float fallback, float width, float included) {
        if (layout.padding[i].unit == Length::Unit::Auto) return fallback + std::max(0.f, width - included);
        return resolve(layout.padding[i], -1, fallback) + width;
    };
    return Edges{side(0, d.top, b.top, own.top), side(1, d.right, b.right, own.right), side(2, d.bottom, b.bottom, own.bottom), side(3, d.left, b.left, own.left)};
}

TextStyle Node::styled(const TextStyle& parent) const {
    TextStyle s = parent;
    float size = static_cast<float>(parent.size);
    if (look.font_size.unit == Length::Unit::Px) size = look.font_size.value;
    if (look.font_size.unit == Length::Unit::Em) size *= look.font_size.value;
    if (look.font_size.unit == Length::Unit::Percent) size *= look.font_size.value / 100;
    s.size = static_cast<int>(std::lround(std::clamp(size, 1.f, 512.f)));
    if (look.color) {
        s.color = look.color;
        s.color_state = look.color_state;
    }
    if (look.align) s.align = *look.align;
    if (look.bold) s.bold = *look.bold;
    if (look.wrap) s.wrap = *look.wrap;
    if (look.line_height.unit != Length::Unit::Auto) {
        float value = look.line_height.value;
        s.line_scale = look.line_multiple ? value : 1;
        s.line_px = look.line_multiple ? 0 : look.line_height.unit == Length::Unit::Px ? value : look.line_height.unit == Length::Unit::Em ? value * size : value * size / 100;
    }
    if (look.accent) s.accent = look.accent;
    if (look.scrollbar) s.scrollbar = look.scrollbar;
    return s;
}

void Node::prepare(const TextStyle& parent) {
    if (look.color_ref) look.color = look.accent ? *look.accent : parent.accent.value_or(kAccent);
    TextStyle own = styled(parent);
    auto pick = [&](char ref) { return ref == 'a' ? accentColor(own, disabled) : textColor(own, disabled); };
    if (look.background_ref) look.background = pick(look.background_ref);
    if (look.base_background_ref) look.base_background = pick(look.base_background_ref);
    for (int i = 0; i < 4; ++i)
        if (look.border_ref[i]) look.border_color[i] = pick(look.border_ref[i]);
    if (look.outline_ref) look.outline_color = pick(look.outline_ref);
    font_size = static_cast<float>(own.size);
    measure(own);
    natural_width = rect.width;
    natural_height = rect.height;
    narrow_width = std::min(narrowWidth(false), natural_width);
    broken_width = std::min(narrowWidth(true), narrow_width);
}

void Node::draw(DrawList& list, const TextStyle& parent) const {
    if (layout.hidden) return;
    TextStyle own = styled(parent);
    if (own.animation && look.color) own.color = glideText(*this, *own.color, *own.animation);
    if (look.opacity < 1) list.pushOpacity(look.opacity);
    paintBox(list, own);
    paint(list, own);
    float width = resolve(look.outline_width, -1, 0);
    if (width > 0) {
        width = std::max(1.f, std::round(width));
        Rect area = outlineRect();
        float grow = std::round(resolve(look.outline_offset, -1, 0)) + width;
        BoxShape shape = shapeOf(area);
        for (int i = 0; i < 4; ++i) {
            if (shape.radius[i] > 0) shape.radius[i] = std::max(0.f, shape.radius[i] + grow);
            shape.border[i] = width;
        }
        if (area.width + 2 * grow > 0 && area.height + 2 * grow > 0)
            list.box(area.x - grow, area.y - grow, area.width + 2 * grow, area.height + 2 * grow, look.outline_color.value_or(textColor(own, disabled)), shape);
    }
    if (look.opacity < 1) list.popOpacity();
}

void Node::paintBox(DrawList& list, const TextStyle& style) const {
    std::optional<Color> fill = background(style);
    if (style.animation) fill = glideBackground(*this, fill, *style.animation);
    drawBox(list, style, rect, fill, gradient(), border());
}

void Node::drawBox(DrawList& list, const TextStyle& style, const Rect& area, std::optional<Color> fill, const GradientPtr& gradient, const Edges& widths, bool with_image) const {
    drawFill(list, area, fill, gradient, widths, with_image);
    drawBorder(list, style, area, widths);
}

BoxShape Node::shapeOf(const Rect& area) const {
    BoxShape shape;
    float side = std::min(area.width, area.height);
    for (int i = 0; i < 4; ++i) shape.radius[i] = resolve(look.radius[i], side, 0);
    return shape;
}

void Node::drawFill(DrawList& list, const Rect& area, std::optional<Color> fill, const GradientPtr& gradient, const Edges& widths, bool with_image) const {
    BoxShape shape = shapeOf(area);
    for (auto it = look.shadows.rbegin(); it != look.shadows.rend(); ++it) list.shadow(area.x, area.y, area.width, area.height, *it, shape);
    if (fill && fill->a > 0) list.box(area.x, area.y, area.width, area.height, *fill, shape);
    if (gradient) list.gradient(area.x, area.y, area.width, area.height, gradient, shape);
    if (look.image && with_image) {
        ImagePlace place = placeImage(*look.image, look.image_fit, area.x + widths.left, area.y + widths.top, area.width - widths.left - widths.right, area.height - widths.top - widths.bottom);
        list.image(area.x, area.y, area.width, area.height, look.image, place, shape);
    }
}

void Node::drawBorder(DrawList& list, const TextStyle& style, const Rect& area, const Edges& widths) const {
    BoxShape shape = shapeOf(area);
    const float width[4] = {widths.top, widths.right, widths.bottom, widths.left};
    Color color[4];
    bool left[4];
    for (int i = 0; i < 4; ++i) {
        color[i] = look.border_color[i] ? *look.border_color[i] : defaultBorderColor(style);
        if (style.animation) color[i] = glideBorder(*this, i, color[i], *style.animation);
        left[i] = width[i] > 0 && color[i].a > 0;
    }
    for (int i = 0; i < 4; ++i) {
        if (!left[i]) continue;
        for (int k = i; k < 4; ++k) {
            bool same = left[k] && color[k] == color[i];
            shape.border[k] = same ? width[k] : 0;
            if (same) left[k] = false;
        }
        for (int k = 0; k < i; ++k) shape.border[k] = 0;
        list.box(area.x, area.y, area.width, area.height, color[i], shape);
    }
}

bool Node::focusable() const { return false; }

Rect Node::outlineRect() const { return rect; }

bool Node::takesText() const { return false; }

bool Node::hasHint() const { return false; }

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

Node* Node::focusTarget() { return nullptr; }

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
    TextStyle own = styled(style);
    for (const NodePtr& child : children) child->paintOverlay(list, own);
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

void Node::setIcon(NodePtr) {}

void Node::setPaneMin(float, float) {}

void Node::setCollapsible(Pane, bool*) {}

void Node::setClosable(std::function<void()>) {}

void Node::setDirty(bool*) {}

bool Node::addOnClick(std::function<void()>) { return false; }

bool Node::addOnChange(std::function<void()>) { return false; }

bool Node::addOnSubmit(std::function<void()>) { return false; }

bool Node::addOnOpen(std::function<void()>) { return false; }

bool Node::addOnClose(std::function<void()>) { return false; }


bool Node::addOnTabClose(std::function<void(int)>) { return false; }

bool Node::addOnPageChange(std::function<void(int)>) { return false; }

bool Node::addOnZoom(std::function<void()>) { return false; }

bool Node::addOnPageZoom(std::function<void(int)>) { return false; }

bool Node::editCommand(Key) { return false; }

unsigned Node::editState() const { return 0; }

bool Node::findText(const std::string&, const FindOptions&) { return false; }

void Node::setModified(bool) {}

void Node::markSaved() {}

bool Node::unsaved() const { return false; }

void Node::replaceText(const std::string&) {}

std::string Node::selection() const { return {}; }

int Node::textLines() const { return 0; }

int Node::caretLine() const { return 0; }

int Node::caretColumn() const { return 0; }

void Node::setZoomPercent(int) {}

void Node::setFontFamily(const std::string&) {}

std::string Node::fontFamily() const { return ""; }

void Node::setFontPixels(int) {}

int Node::fontPixels() const { return 0; }

std::string Node::fontError() const { return ""; }

int Node::zoomPercent() const { return 0; }

std::size_t Node::cursorAt() const { return static_cast<std::size_t>(-1); }

bool Node::moveToLine(int) { return false; }

void Node::setWrapping(bool) {}

int Node::wrapping() const { return -1; }

int Node::replaceAllText(const std::string&, const std::string&, const FindOptions&) { return 0; }

bool Node::visibilityChanged() const { return visible_when && shown_visible != visible_when(); }

void Node::setShortcut(const std::string&) {}

std::string Node::shortcutError() const { return {}; }

void Node::chain(std::function<void()>& slot, std::function<void()> f) {
    if (!f) return;
    if (!slot) {
        slot = std::move(f);
        return;
    }
    slot = [first = std::move(slot), second = std::move(f)] {
        first();
        second();
    };
}

void Node::closePopups() {
    for (const NodePtr& child : children) child->closePopups();
}

void Node::measure(const TextStyle& style) {
    font_size = static_cast<float>(style.size);
    for (const NodePtr& child : children) child->prepare(style);
}

void Node::place(float x, float y) {
    rect.x = x;
    rect.y = y;
    for (const NodePtr& child : children) child->place(x, y);
}

void Node::paint(DrawList& list, const TextStyle& style) const {
    for (const NodePtr& child : children) child->draw(list, style);
}

bool Node::clickable() const { return false; }

void Node::click() {}

bool Node::changed() const {
    for (const NodePtr& child : children)
        if (child->layout.hidden ? child->shown_enabled != child->isEnabled() || child->visibilityChanged() : child->needsPaint()) return true;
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

NodePtr detail::makeColumn() { return std::make_unique<Box>("column", false); }

NodePtr detail::makeRow() { return std::make_unique<Box>("row", true); }

void detail::addChild(Node& parent, NodePtr child) {
    if (child) parent.children.push_back(std::move(child));
}

void detail::setId(Node& node, const std::string& name) {
    if (!node.id.empty()) node.names.erase(std::remove(node.names.begin(), node.names.end(), "#" + node.id), node.names.end());
    node.id = name;
    if (!name.empty()) node.names.push_back("#" + name);
    bumpTree();
}

void detail::addClasses(Node& node, const std::string& names) {
    std::string name;
    for (char c : names + " ") {
        if (c != ' ') {
            name += c;
        } else if (!name.empty()) {
            node.names.push_back(name[0] == '.' ? name.substr(1) : name);
            name.clear();
        }
    }
}

void detail::applyAttrs(Node& node, const Attrs& attrs) {
    if (attrs.id.set() && !attrs.id.str().empty()) setId(node, attrs.id.str());
    if (attrs.cls.set()) addClasses(node, attrs.cls.str());
}

namespace {

template <class T>
std::shared_ptr<T> owned(Node& node, T start) {
    auto value = std::make_shared<T>(std::move(start));
    node.own = value;
    return value;
}

LabelPart textOf(const std::shared_ptr<std::string>& text) {
    std::string* at = text.get();
    return [at] { return *at; };
}

NodePtr iconOrNone(const Name& source) { return source.set() && !source.str().empty() ? icon(source.str()) : NodePtr{}; }

template <class T>
NodePtr done(std::unique_ptr<T> node, const Attrs& attrs) {
    applyAttrs(*node, attrs);
    return NodePtr(std::move(node));
}

}  // namespace

NodePtr detail::makeBox(const char* type, bool row, const Attrs& attrs) {
    if (std::string_view(type) == "grid") return done(std::make_unique<Grid>(), attrs);
    return done(std::make_unique<Box>(type, row), attrs);
}

NodePtr detail::makeWindowPart(const char* type, const Attrs& attrs) {
    std::string_view kind = type;
    if (kind == "menubar") return done(std::make_unique<MenuBar>(), attrs);
    if (kind == "titlebar") return done(std::make_unique<TitleBar>(), attrs);
    return done(std::make_unique<Box>("statusbar", true), attrs);
}

NodePtr detail::makeLabel(std::vector<LabelPart> parts) { return std::make_unique<Label>(std::move(parts)); }

NodePtr detail::makeButton(NodePtr icon, std::vector<LabelPart> parts, std::function<void()> on_click) { return std::make_unique<Button>(std::move(icon), std::move(parts), std::move(on_click)); }

NodePtr detail::makeDialog(bool& open, std::vector<LabelPart> title, NodePtr content, std::function<void()> on_close) {
    return std::make_unique<DialogBox>(open, std::move(title), std::move(content), std::move(on_close));
}

NodePtr detail::makeTitleBar() { return std::make_unique<TitleBar>(); }

NodePtr detail::makeStatusBar() { return std::make_unique<Box>("statusbar", true); }

NodePtr detail::makeMenu(const Attrs& attrs, const Name& label, bool) { return done(std::make_unique<Menu>(label.str()), attrs); }

NodePtr detail::makeContextMenu(const Attrs& attrs, std::string target) { return done(std::make_unique<ContextMenu>(std::move(target)), attrs); }

NodePtr hsplit(Attrs attrs, NodePtr first, NodePtr second) { return done(std::make_unique<Splitter>(std::move(first), std::move(second), false, nullptr), attrs); }

NodePtr vsplit(Attrs attrs, NodePtr first, NodePtr second) { return done(std::make_unique<Splitter>(std::move(first), std::move(second), true, nullptr), attrs); }

NodePtr spacer() { return std::make_unique<Spacer>(); }

NodePtr separator() { return std::make_unique<Separator>(); }

NodePtr collapse(Attrs attrs, Name label, bool open, NodePtr child) {
    struct Data {
        bool open;
        std::string title;
    };
    auto data = std::make_shared<Data>(Data{open, label.str()});
    std::string* title = &data->title;
    auto node = std::make_unique<Collapse>(nullptr, std::vector<LabelPart>{[title] { return *title; }}, std::move(child), &data->open);
    node->own = data;
    node->values.flag = &data->open;
    node->values.text = title;
    return done(std::move(node), attrs);
}

NodePtr pages(Attrs attrs, std::vector<NodePtr> items, int index) {
    auto value = std::make_shared<int>(index);
    auto node = std::make_unique<Tabs>(*value, std::move(items), nullptr, TabsMode::PagesOnly);
    node->own = value;
    node->values.index = value.get();
    return done(std::move(node), attrs);
}

NodePtr label(Attrs attrs, Name text) {
    auto value = std::make_shared<std::string>(text.str());
    auto node = std::make_unique<Label>(std::vector<LabelPart>{textOf(value)});
    node->own = value;
    node->values.text = value.get();
    return done(std::move(node), attrs);
}

NodePtr image(Attrs attrs, const std::string& path) {
    auto value = std::make_shared<std::string>(path);
    auto node = std::make_unique<ImageView>(path, value.get());
    node->own = value;
    node->values.text = value.get();
    return done(std::move(node), attrs);
}

NodePtr progress(Attrs attrs, double min, double max) {
    auto value = std::make_shared<double>(min);
    double* at = value.get();
    auto node = std::make_unique<Progress>([at] { return *at; }, [min] { return min; }, [max] { return max; });
    node->own = value;
    node->values.get_number = [at] { return *at; };
    node->values.set_number = [at, min, max](double next) { *at = std::clamp(next, std::min(min, max), std::max(min, max)); };
    return done(std::move(node), attrs);
}

NodePtr button(ButtonAttrs attrs, Name label, Name source) {
    auto value = std::make_shared<std::string>(label.str());
    auto node = std::make_unique<Button>(iconOrNone(source), std::vector<LabelPart>{textOf(value)}, nullptr);
    node->own = value;
    node->values.text = value.get();
    applyAttrs(*node, Attrs{attrs.id, attrs.cls});
    if (!attrs.tooltip.set()) return NodePtr(std::move(node));
    return wrapTip(std::move(node), attrs.tooltip.str());
}

NodePtr detail::wrapTip(NodePtr widget, std::string text) {
    auto value = std::make_shared<std::string>(std::move(text));
    auto tip = std::make_unique<Tooltip>(std::vector<LabelPart>{textOf(value)}, std::move(widget));
    tip->own = value;
    tip->values.text = value.get();
    return NodePtr(std::move(tip));
}

NodePtr checkbox(Attrs attrs, Name text, bool checked) {
    auto value = std::make_shared<bool>(checked);
    auto node = std::make_unique<Checkbox>(text.str(), *value);
    node->own = value;
    node->values.flag = value.get();
    return done(std::move(node), attrs);
}

NodePtr toggle(Attrs attrs, Name text, bool checked) {
    auto value = std::make_shared<bool>(checked);
    auto node = std::make_unique<Switch>(text.str(), *value, nullptr);
    node->own = value;
    node->values.flag = value.get();
    return done(std::move(node), attrs);
}

NodePtr radio(Attrs attrs, std::vector<std::string> items, int index) {
    auto node = std::make_unique<RadioGroup>();
    node->value = index;
    node->items = std::move(items);
    node->build();
    node->values.index = &node->value;
    node->values.items = &node->items;
    return done(std::move(node), attrs);
}

namespace {

struct Choices {
    int index = 0;
    std::vector<std::string> items;
};

}  // namespace

NodePtr dropdown(Attrs attrs, std::vector<std::string> items, int index) {
    auto value = std::make_shared<Choices>(Choices{index, std::move(items)});
    auto node = std::make_unique<ComboBox>(value->index, &value->items, std::vector<std::string>(), nullptr);
    node->own = value;
    node->values.index = &value->index;
    node->values.items = &value->items;
    return done(std::move(node), attrs);
}

NodePtr detail::makeSlider(const Attrs& attrs, double min, double max, double value, bool integral) {
    auto number = std::make_shared<double>(integral ? std::round(value) : value);
    double* at = number.get();
    auto get = [at] { return *at; };
    auto set = [at, integral](double next) { *at = integral ? std::round(next) : next; };
    auto node = std::make_unique<SliderBox>(get, set, [min] { return min; }, [max] { return max; }, integral ? 1 : 0, nullptr);
    node->own = number;
    node->values.get_number = get;
    node->values.set_number = set;
    return done(std::move(node), attrs);
}

NodePtr list(Attrs attrs, std::vector<std::string> items, int index) {
    auto value = std::make_shared<Choices>(Choices{index, std::move(items)});
    auto node = std::make_unique<ListBox>(value->index, &value->items, std::vector<std::string>{}, 6, nullptr, nullptr);
    node->own = value;
    node->values.index = &value->index;
    node->values.items = &value->items;
    return done(std::move(node), attrs);
}

namespace {

struct TableData {
    int index = 0;
    std::vector<std::vector<Cell>> rows;
};

struct TreeData {
    int index = 0;
    std::vector<TreeNode> nodes;
};

}  // namespace

std::vector<std::vector<Cell>> detail::toCells(const std::vector<std::vector<std::string>>& rows) {
    std::vector<std::vector<Cell>> cells;
    cells.reserve(rows.size());
    for (const auto& row : rows) cells.emplace_back(row.begin(), row.end());
    return cells;
}

NodePtr table(Attrs attrs, std::vector<std::string> headers, std::vector<std::vector<Cell>> rows, int index) {
    auto value = std::make_shared<TableData>(TableData{index, std::move(rows)});
    auto node = std::make_unique<Table>(value->index, std::move(headers), &value->rows, Table::Rows(), 8, nullptr, nullptr);
    node->own = value;
    node->values.index = &value->index;
    node->values.rows = &value->rows;
    return done(std::move(node), attrs);
}

NodePtr tree(Attrs attrs, std::vector<TreeNode> nodes, int index) {
    auto value = std::make_shared<TreeData>(TreeData{index, std::move(nodes)});
    auto node = std::make_unique<Tree>(value->index, &value->nodes, std::vector<TreeNode>(), 8, nullptr, nullptr);
    node->own = value;
    node->values.index = &value->index;
    node->values.tree = &value->nodes;
    return done(std::move(node), attrs);
}

NodePtr sidebar(Attrs attrs, std::vector<SidebarItem> items, int index) {
    auto node = std::make_unique<SideBar>();
    node->value = index;
    node->items = std::move(items);
    node->build();
    node->values.index = &node->value;
    node->values.sidebar = &node->items;
    return done(std::move(node), attrs);
}

NodePtr item(Attrs attrs, Name label, Name source) { return done(std::make_unique<Item>(iconOrNone(source), label.str(), std::string(), nullptr), attrs); }

NodePtr itemList(Attrs attrs, std::vector<std::string> items) { return done(std::make_unique<ItemList>(std::move(items)), attrs); }

NodePtr checkItem(Attrs attrs, Name label, bool checked) {
    auto value = std::make_shared<bool>(checked);
    auto node = std::make_unique<CheckItem>(label.str(), std::string(), *value);
    node->own = value;
    node->values.flag = value.get();
    return done(std::move(node), attrs);
}

NodePtr dialog(Attrs attrs, Name title, NodePtr child) {
    struct Data {
        bool open = false;
        std::string title;
    };
    auto data = std::make_shared<Data>(Data{false, title.str()});
    std::string* text = &data->title;
    auto node = std::make_unique<DialogBox>(data->open, std::vector<LabelPart>{[text] { return *text; }}, std::move(child), nullptr);
    node->own = data;
    node->values.text = text;
    return done(std::move(node), attrs);
}

std::string detail::formatNumber(double value) {
    std::string text = std::to_string(value);
    std::size_t point = text.find_first_of(".,");
    if (point == std::string::npos) return text;
    std::size_t last = text.find_last_not_of('0');
    text.erase(last == point ? point : last + 1);
    return text == "-0" ? "0" : text;
}

namespace detail {

struct StyleWatch {
    std::string path;
    std::vector<std::string> files;
    std::vector<FileStamp> loaded;
    std::vector<FileStamp> seen;
    double next = 0;

    std::vector<FileStamp> stamps() const {
        std::vector<FileStamp> out{stampOf(findFile("", path))};
        for (const std::string& file : files) out.push_back(stampOf(file));
        return out;
    }
};

}  // namespace detail

namespace {

constexpr double kFrameMs = 16;
constexpr double kToastLinger = 1000;
constexpr std::size_t kMaxToasts = 5;
constexpr double kWatchMs = 500;
constexpr double kSettleMs = 100;

double steadyTime() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

void findPath(const Node& node, float x, float y, std::vector<const Node*>& path) {
    if (node.layout.hidden) return;
    bool inside = node.rect.contains(x, y);
    std::size_t depth = path.size();
    path.push_back(&node);
    if (node.shows(x, y)) {
        for (bool absolute : {true, false})
            for (auto it = node.children.rbegin(); it != node.children.rend(); ++it) {
                if ((*it)->layout.absolute != absolute) continue;
                findPath(**it, x, y, path);
                if (path.size() > depth + 1) return;
            }
    }
    if (!inside) path.pop_back();
}

bool chainTo(const Node& from, const Node* target, std::vector<const Node*>& out) {
    out.push_back(&from);
    if (&from == target) return true;
    for (const NodePtr& child : from.children)
        if (chainTo(*child, target, out)) return true;
    for (const Node* part : from.parts)
        if (chainTo(*part, target, out)) return true;
    out.pop_back();
    return false;
}

std::string hexColor(Color c) {
    char text[12];
    if (c.a == 255)
        std::snprintf(text, sizeof(text), "#%02x%02x%02x", c.r, c.g, c.b);
    else
        std::snprintf(text, sizeof(text), "#%02x%02x%02x%02x", c.r, c.g, c.b, c.a);
    return text;
}

std::string edgesText(const Edges& e) {
    if (e.top == e.right && e.top == e.bottom && e.top == e.left) return formatNumber(e.top);
    return formatNumber(e.top) + " " + formatNumber(e.right) + " " + formatNumber(e.bottom) + " " + formatNumber(e.left);
}

std::string selectorOf(const Node& node) {
    std::string out = node.part_name ? std::string("::") + node.part_name : std::string(node.type());
    for (const std::string& name : node.names) out += name[0] == '#' ? name : "." + name;
    if ((node.hovered || node.open) && !node.disabled) out += ":hover";
    if (node.pressed && !node.disabled) out += ":active";
    if (node.focused) out += ":focus";
    if (node.disabled) out += ":disabled";
    if (node.checked()) out += ":checked";
    return out;
}

}  // namespace

struct Poster::Mailbox {
    std::mutex mutex;
    std::vector<std::function<void()>> list;
    unsigned window = 0;
    bool alive = true;
    bool woken = false;
};

bool Poster::operator()(std::function<void()> function) const {
    if (!box_ || !function) return false;
    std::lock_guard<std::mutex> lock(box_->mutex);
    if (!box_->alive) return false;
    box_->list.push_back(std::move(function));
    if (!box_->woken) {
        box_->woken = true;
        Window::wake(box_->window);
    }
    return true;
}

Poster::operator bool() const {
    if (!box_) return false;
    std::lock_guard<std::mutex> lock(box_->mutex);
    return box_->alive;
}

struct Ui::Ask {
    bool open = true;
    bool finished = false;
    int picked = -1;
    int cancel = 0;
    Node* node = nullptr;
    std::function<void(int)> done;
};

struct Ui::Fonts {
    Font regular;
    Font bold;
    bool regular_tried = false;
    bool bold_tried = false;
};

Ui::Ui(Window& window, Renderer& renderer) : window_(window), renderer_(renderer), root_(std::make_unique<Page>(std::make_unique<Root>())), fonts_(std::make_shared<Fonts>()), sheet_(std::make_unique<StyleSheet>()) {
    window_.stopTextInput();
    clock_ = steadyTime;
    mail_.box_ = std::make_shared<Poster::Mailbox>();
    mail_.box_->window = window_.id();
}

Ui::~Ui() {
    {
        std::lock_guard<std::mutex> lock(mail_.box_->mutex);
        mail_.box_->alive = false;
    }
    if (closed_) {
        window_.dropFrame();
        return;
    }
    if (title_) {
        window_.hide();
        window_.setFrame(nullptr);
    }
    window_.setFrameLook({});
}

void Ui::setFont(const Font& font, int size) {
    style_.font = &font;
    style_.size = size;
    if (style_.bold_font == &fonts_->bold) style_.bold_font = nullptr;
    layout();
    dirty_ = true;
}

void Ui::setBoldFont(const Font& font) {
    style_.bold_font = &font;
    layout();
    dirty_ = true;
}

void Ui::add(NodePtr node) { attach(std::move(node)); }

void Ui::attach(NodePtr node) {
    if (!node) return;
    std::string_view kind = node->type();
    if (kind == "menubar") {
        setMenuBar(std::move(node));
        return;
    }
    if (kind == "titlebar") {
        setTitleBar(std::move(node));
        return;
    }
    if (kind == "statusbar") {
        setStatusBar(std::move(node));
        return;
    }
    addChild(*root_->children.front(), std::move(node));
    layout();
    dirty_ = true;
}


void Ui::setStatusBar(NodePtr bar) {
    setHover(nullptr);
    pressed_ = nullptr;
    if (focused_ && status_ && owns(*status_, focused_)) setFocus(nullptr);
    if (popup_ && status_ && owns(*status_, popup_)) popup_ = nullptr;
    if (bar && std::string_view(bar->type()) != "statusbar") {
        NodePtr outer = makeStatusBar();
        addChild(*outer, std::move(bar));
        bar = std::move(outer);
    }
    status_ = std::move(bar);
    layout();
    dirty_ = true;
}

void Ui::showDialog(FileDialog kind, std::vector<FileFilter> filters, std::string name, std::function<void(const std::string&)> done) {
    window_.showFileDialog(kind, filters, name, [done = std::move(done), life = std::weak_ptr<int>(life_)](std::vector<std::string> files) {
        if (life.expired()) return;
        if (done) done(files.empty() ? std::string() : files.front());
    });
}

void Ui::showDialog(FileDialog kind, std::vector<FileFilter> filters, std::string name, std::function<void(const std::vector<std::string>&)> done) {
    window_.showFileDialog(kind, filters, name, [done = std::move(done), life = std::weak_ptr<int>(life_)](std::vector<std::string> files) {
        if (life.expired()) return;
        if (done) done(files);
    });
}

void Ui::toast(const std::string& text, int milliseconds) { showToast(text, milliseconds); }

void Ui::showToast(std::string text, double milliseconds) {
    if (!toasts_) toasts_ = std::make_unique<ToastLayer>();
    auto box = std::make_unique<ToastBox>();
    box->text = std::move(text);
    box->due = clock_() + std::max(0.0, milliseconds);
    toasts_->children.push_back(std::move(box));
    while (toasts_->children.size() > kMaxToasts) {
        Node* old = toasts_->children.front().get();
        if (hovered_ == old) setHover(nullptr);
        if (pressed_ == old) pressed_ = nullptr;
        toasts_->children.erase(toasts_->children.begin());
    }
    dirty_ = true;
}

Node* Ui::toastAt(float x, float y) const { return toasts_ ? toasts_->hit(x, y) : nullptr; }

void Ui::dropToasts() {
    if (!toasts_) return;
    double now = clock_();
    auto& list = toasts_->children;
    for (auto it = list.begin(); it != list.end();) {
        auto& box = static_cast<ToastBox&>(**it);
        if (box.hovered && !box.gone) box.due = std::max(box.due, now + kToastLinger);
        if (box.gone || now >= box.due) {
            if (hovered_ == &box) hovered_ = nullptr;
            if (pressed_ == &box) pressed_ = nullptr;
            it = list.erase(it);
            dirty_ = true;
        } else {
            ++it;
        }
    }
}

void Ui::placeToasts(const TextStyle& base, const Size& view, float bottom) {
    if (!toasts_ || toasts_->children.empty()) return;
    toasts_->prepare(base);
    Edges pad = toasts_->padding();
    float gap = std::max(0.f, toasts_->resolve(toasts_->layout.row_gap, -1, 0));
    float y = bottom - pad.bottom;
    float right = static_cast<float>(view.width) - pad.right;
    for (auto it = toasts_->children.rbegin(); it != toasts_->children.rend(); ++it) {
        Node& box = **it;
        y -= box.rect.height;
        box.rect.x = std::round(std::max(pad.left, right - box.rect.width));
        box.rect.y = std::round(y);
        y -= gap;
    }
}

double Ui::toastWait() const {
    double wait = -1;
    if (!toasts_) return wait;
    double now = clock_();
    for (const NodePtr& node : toasts_->children) {
        auto& box = static_cast<const ToastBox&>(*node);
        if (box.hovered) continue;
        double left = std::max(0.0, box.due - now);
        wait = wait < 0 ? left : std::min(wait, left);
    }
    return wait;
}

void Ui::setTitleBar(NodePtr bar) {
    setHover(nullptr);
    pressed_ = nullptr;
    if (focused_ && title_ && owns(*title_, focused_)) setFocus(nullptr);
    if (popup_ && title_ && owns(*title_, popup_)) popup_ = nullptr;
    if (bar && !dynamic_cast<TitleBar*>(bar.get())) {
        NodePtr outer = makeTitleBar();
        addChild(*outer, std::move(bar));
        bar = std::move(outer);
    }
    title_ = std::move(bar);
    if (title_) {
        using Kind = TitleButton::Kind;
        if (title_->children.empty()) addChild(*title_, label({}, window_.title()));
        auto maximized = [this] { return window_.maximized(); };
        NodePtr buttons = std::make_unique<TitleButtons>();
        addChild(*buttons, std::make_unique<TitleButton>(Kind::Minimize, [this] { window_.minimize(); }, maximized));
        if (window_.resizable()) addChild(*buttons, std::make_unique<TitleButton>(Kind::Maximize, [this] { window_.toggleMaximize(); }, maximized));
        addChild(*buttons, std::make_unique<TitleButton>(Kind::Close, [this] { requestClose(true); }, maximized));
        addChild(*title_, std::move(buttons));
        window_.setFrame([this](float x, float y) { return framePart(x, y); });
    } else {
        window_.setFrame(nullptr);
    }
    layout();
    dirty_ = true;
}

Window::FrameLook Ui::frameLook() const {
    using Corners = Window::Corners;
    const Node& content = *root_->children.front();
    Window::FrameLook out;
    bool set = false;
    float radius = 0;
    for (const Length& length : content.look.radius) {
        if (length.unit == Length::Unit::Auto) continue;
        set = true;
        radius = std::max(radius, content.resolve(length, kWidgetWidth, 0));
    }
    if (set)
        out.corners = radius <= 0 ? Corners::Square : radius <= kSmallCorner ? Corners::Small : Corners::Round;
    else if (title_)
        out.corners = Corners::Round;
    out.shadow = title_ && !content.look.no_shadow;
    return out;
}

Window::FramePart Ui::framePart(float x, float y) {
    using Part = Window::FramePart;
    if (!title_ || pressed_) return Part::Content;
    if (window_.resizable() && !window_.maximized()) {
        Size view = window_.size();
        float right = static_cast<float>(view.width) - x;
        float bottom = static_cast<float>(view.height) - y;
        if (std::min({x, y, right, bottom}) < kFrameEdge) {
            if (y < kFrameCorner && x < kFrameCorner) return Part::TopLeft;
            if (y < kFrameCorner && right < kFrameCorner) return Part::TopRight;
            if (bottom < kFrameCorner && x < kFrameCorner) return Part::BottomLeft;
            if (bottom < kFrameCorner && right < kFrameCorner) return Part::BottomRight;
            return y < kFrameEdge ? Part::Top : bottom < kFrameEdge ? Part::Bottom : x < kFrameEdge ? Part::Left : Part::Right;
        }
    }
    if (popupOpen() || !title_->rect.contains(x, y) || title_->hit(x, y)) return Part::Content;
    return Part::Title;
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
    animation_.enabled = sheet_->animates();
    layout();
    dirty_ = true;
    return style_error_.empty();
}

bool Ui::loadStyle(const std::string& path) {
    std::string found = findFile("", path);
    std::ifstream file = cx::gui::openFile(found);
    if (!file) {
        style_error_ = "cannot open the style file: " + path;
        return false;
    }
    sheet_->setOrigin(found, path);
    bool ok = setStyle(std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()));
    sheet_->setOrigin("", "");
    if (watch_ && watch_->path == path) {
        watch_->files = sheet_->imports();
        watch_->loaded = watch_->seen = watch_->stamps();
    }
    return ok;
}

bool Ui::watchStyle(const std::string& path) {
    watch_ = std::make_unique<StyleWatch>();
    watch_->path = path;
    watch_->loaded = watch_->seen = watch_->stamps();
    watch_->next = steadyTime() + kWatchMs;
    return loadStyle(path);
}

bool Ui::checkStyle() {
    if (!watch_ || steadyTime() < watch_->next) return false;
    std::vector<FileStamp> now = watch_->stamps();
    bool settled = now == watch_->seen;
    watch_->seen = now;
    watch_->next = steadyTime() + (settled ? kWatchMs : kSettleMs);
    if (!settled || !now[0].exists || now == watch_->loaded) return false;
    watch_->loaded = now;
    if (!loadStyle(watch_->path)) std::fprintf(stderr, "cx::gui: %s\n%s\n", watch_->path.c_str(), style_error_.c_str());
    return true;
}

static void collectShortcutErrors(const Node& node, std::string& out) {
    out += node.shortcutError();
    for (const NodePtr& child : node.children) collectShortcutErrors(*child, out);
}

Node* Ui::findMenuShortcut(const Event& e) {
    loose_plus = false;
    Node* found = bar_->findShortcut(e);
    if (!found && e.shift && (e.key == Key::Equal || e.key == Key::Plus)) {
        loose_plus = true;
        found = bar_->findShortcut(e);
        loose_plus = false;
    }
    return found;
}


static void collectFontErrors(const Node& node, std::string& out) {
    out += node.fontError();
    for (const NodePtr& child : node.children) collectFontErrors(*child, out);
}



void Ui::layout() {
    resolveContexts();
    syncTabs(false);
    float top = 0;
    Size view = window_.size();
    Node& content = *root_->children.front();
    root_->updateEnabled(true);
    if (title_) title_->updateEnabled(true);
    if (bar_) bar_->updateEnabled(true);
    if (status_) status_->updateEnabled(true);
    dropToasts();
    animation_.now = clock_();
    if (style_.font == &fonts_->regular && !style_.bold_font && sheet_->bold()) {
        if (!fonts_->bold_tried) {
            fonts_->bold_tried = true;
            fonts_->bold.loadDefault(true);
        }
        if (fonts_->bold.ok()) style_.bold_font = &fonts_->bold;
    }
    std::vector<Node*> bars;
    if (title_) bars.push_back(title_.get());
    if (bar_) bars.push_back(bar_.get());
    if (status_) bars.push_back(status_.get());
    if (toasts_ && !toasts_->children.empty()) bars.push_back(toasts_.get());
    if (sheet_->usesScheme()) sheet_->setDark(Window::darkTheme());
    sheet_->apply(content, bars, animation_, root_.get());
    applyVisible(*root_);
    for (Node* bar : bars) applyVisible(*bar);
    if (listOpen() && !reachable(*root_, popup_) && !(title_ && reachable(*title_, popup_)) && !(status_ && reachable(*status_, popup_))) closePopups();
    TextStyle base = content.styled(style_);
    if (title_ && !title_->layout.hidden) {
        title_->prepare(base);
        static_cast<TitleBar&>(*title_).fit(static_cast<float>(view.width));
        title_->place(0, 0);
        top = title_->rect.height;
    }
    float below_title = top;
    if (bar_) {
        bar_->prepare(base);
        bar_->place(0, top);
        bar_->rect.width = static_cast<float>(view.width);
        top += bar_->rect.height;
        bar_->layoutOverlay(style_, view);
    }
    float bottom = static_cast<float>(view.height);
    if (status_ && !status_->layout.hidden) {
        status_->prepare(base);
        float width = static_cast<float>(view.width);
        status_->rect.width = width;
        status_->rect.height = status_->heightFor(width);
        bottom = std::max(top, bottom - status_->rect.height);
        status_->place(0, bottom);
    }
    auto& page = static_cast<Page&>(*root_);
    page.setView(static_cast<float>(view.width), bottom - top);
    page.measure(style_);
    page.place(0, top);
    if (syncDialogs()) {
        layout();
        return;
    }
    Rect area{0, below_title, static_cast<float>(view.width), std::max(0.f, static_cast<float>(view.height) - below_title)};
    auto anchored = [&](Node* node) {
        auto* box = static_cast<DialogBox*>(node);
        if (!box->floating()) return;
        Rect at = root_->rect;
        if (!box->anchor().empty())
            if (Node* target = lookup(box->anchor())) at = target->rect;
        const std::string& corner = box->corner();
        if (corner != "top right" && corner != "top left" && corner != "bottom right" && corner != "bottom left") problem("unknown corner '" + corner + "' (use top right, top left, bottom right or bottom left)");
        box->setAnchorRect(at);
    };
    for (Node* panel : floats_) {
        anchored(panel);
        static_cast<DialogBox*>(panel)->layoutLayer(area);
    }
    for (Node* dialog : dialogs_) {
        anchored(dialog);
        static_cast<DialogBox*>(dialog)->layoutLayer(area);
    }
    if (listOpen()) popup_->layoutOverlay(style_, view);
    placeToasts(base, view, bottom);
    if (tip_) {
        bool here = false;
        if (dialogs_.empty())
            here = present(*root_, tip_) || (title_ && present(*title_, tip_)) || (status_ && present(*status_, tip_));
        else
            for (const NodePtr& child : dialogs_.back()->children) here = here || present(*child, tip_);
        if (!here) {
            tip_ = nullptr;
            tip_open_ = false;
        }
    }
    if (tipDue() && !popupOpen()) tip_open_ = true;
    if (tip_open_ && (popupOpen() || !static_cast<Tooltip*>(tip_)->hasTip())) tip_open_ = false;
    if (tip_open_) static_cast<Tooltip*>(tip_)->layoutTip(view);
}

Node* Ui::tipAt(float x, float y) {
    if (popupOpen()) return nullptr;
    if (title_ && !title_->layout.hidden && title_->rect.contains(x, y)) return findWrapper(*title_, x, y, true);
    if (!dialogs_.empty()) {
        for (const NodePtr& child : dialogs_.back()->children)
            if (Node* found = findWrapper(*child, x, y, true)) return found;
        return nullptr;
    }
    if (bar_ && bar_->rect.contains(x, y)) return nullptr;
    for (auto it = floats_.rbegin(); it != floats_.rend(); ++it)
        if ((*it)->rect.contains(x, y)) {
            for (const NodePtr& child : (*it)->children)
                if (Node* found = findWrapper(*child, x, y, true)) return found;
            return nullptr;
        }
    if (status_ && !status_->layout.hidden && status_->rect.contains(x, y)) return findWrapper(*status_, x, y, true);
    return findWrapper(*root_, x, y, true);
}

Node* Ui::contextAt(float x, float y) {
    if (title_ && !title_->layout.hidden && title_->rect.contains(x, y)) return findWrapper(*title_, x, y, false);
    if (!dialogs_.empty()) {
        for (const NodePtr& child : dialogs_.back()->children)
            if (Node* found = findWrapper(*child, x, y, false)) return found;
        return nullptr;
    }
    if (bar_ && bar_->rect.contains(x, y)) return nullptr;
    if (status_ && !status_->layout.hidden && status_->rect.contains(x, y)) return findWrapper(*status_, x, y, false);
    return findWrapper(*root_, x, y, false);
}

Node* Ui::contextOf(const Node* node) {
    if (!node) return nullptr;
    Node* found = !dialogs_.empty() ? wrapperOwning(*dialogs_.back(), node, false) : status_ && owns(*status_, node) ? wrapperOwning(*status_, node, false) : wrapperOwning(*root_, node, false);
    return found && found->isEnabled() && (found->children.empty() || found->children[0]->isEnabled()) ? found : nullptr;
}

bool Ui::openContext(Node* wrapper, float x, float y) {
    auto* context = dynamic_cast<ContextMenu*>(wrapper);
    if (!context || !context->isEnabled() || (!context->children.empty() && !context->children[0]->isEnabled())) return false;
    closePopups();
    if (pressed_) {
        pressed_->pressed = false;
        pressed_ = nullptr;
    }
    context->openAt(x, y);
    popup_ = context;
    aiming_ = false;
    layout();
    dirty_ = true;
    return true;
}

Node* Ui::openMenus() const {
    if (auto* context = listOpen() ? dynamic_cast<ContextMenu*>(popup_) : nullptr) return context->menu();
    return bar_ && bar_->hasOpenPopup() ? bar_.get() : nullptr;
}

void Ui::aimTip(Node* target) {
    if (target == tip_) return;
    bool instant = tip_open_;
    if (tip_open_) dirty_ = true;
    tip_ = target;
    tip_open_ = false;
    tip_blocked_ = false;
    if (target) tip_due_ = clock_() + (instant ? 0 : static_cast<Tooltip*>(target)->delay());
}

void Ui::dropTip(bool block) {
    if (tip_open_) dirty_ = true;
    tip_open_ = false;
    tip_blocked_ = block;
    if (!block) tip_ = nullptr;
}

bool Ui::tipDue() const { return tip_ && !tip_open_ && !tip_blocked_ && clock_() >= tip_due_; }

bool Ui::syncTabs(bool run_pending) {
    auto collect = [&] {
        std::vector<Tabs*> all;
        collectAllTabs(*root_, all);
        if (title_) collectAllTabs(*title_, all);
        if (status_) collectAllTabs(*status_, all);
        return all;
    };
    if (run_pending)
        for (Tabs* tabs : collect())
            if (tabs->hasPending()) {
                tabs->runPending();
                dirty_ = true;
            }
    bool rebuilt = false;
    for (int round = 0; round < 64; ++round) {
        std::vector<Tabs*> all = collect();
        auto it = std::find_if(all.begin(), all.end(), [](Tabs* tabs) { return tabs->stale(); });
        if (it == all.end()) break;
        Tabs& tabs = **it;
        auto inside = [&](const Node* node) { return node && node != &tabs && owns(tabs, node); };
        bool bar_focus = inside(focused_) && tabButtonOf(focused_);
        forgetInside(inside);
        tabs.rebuild();
        if (bar_focus && tabs.button(tabs.current())) {
            focused_ = tabs.button(tabs.current());
            focused_->focused = true;
        }
        rebuilt = true;
        dirty_ = true;
    }
    return rebuilt;
}

void Ui::forgetInside(const std::function<bool(const Node*)>& inside) {
    if (inside(focused_)) {
        if (focused_->takesText()) {
            window_.clearComposition();
            window_.stopTextInput();
        }
        focused_ = nullptr;
    }
    if (inside(hovered_)) hovered_ = nullptr;
    if (inside(pressed_)) pressed_ = nullptr;
    if (inside(popup_)) popup_ = nullptr;
    if (inside(tip_)) {
        tip_ = nullptr;
        tip_open_ = false;
    }
    for (std::size_t i = dialogs_.size(); i-- > 0;)
        if (inside(dialogs_[i])) {
            dialogs_.erase(dialogs_.begin() + static_cast<std::ptrdiff_t>(i));
            before_.erase(before_.begin() + static_cast<std::ptrdiff_t>(i));
        }
    for (Node*& back : before_)
        if (inside(back)) back = nullptr;
    all_dialogs_.erase(std::remove_if(all_dialogs_.begin(), all_dialogs_.end(), inside), all_dialogs_.end());
    for (std::size_t i = floats_.size(); i-- > 0;)
        if (inside(floats_[i])) {
            floats_.erase(floats_.begin() + static_cast<std::ptrdiff_t>(i));
            float_before_.erase(float_before_.begin() + static_cast<std::ptrdiff_t>(i));
        }
    for (Node*& back : float_before_)
        if (inside(back)) back = nullptr;
}

bool Ui::syncDialogs() {
    bool changed = false;
    std::vector<Node*> all;
    collectDialogs(*root_, all, false);
    all_dialogs_ = all;
    for (std::size_t i = dialogs_.size(); i-- > 0;) {
        auto* dialog = static_cast<DialogBox*>(dialogs_[i]);
        bool alive = std::find(all.begin(), all.end(), dialog) != all.end();
        if (alive && dialog->isOpen()) continue;
        Node* back = before_[i];
        bool held = focused_ && alive && dialog->owns(focused_);
        dialogs_.erase(dialogs_.begin() + static_cast<std::ptrdiff_t>(i));
        before_.erase(before_.begin() + static_cast<std::ptrdiff_t>(i));
        if (held || !focused_) setFocus(back && (reachable(*root_, back) || inDialog(back)) ? back : nullptr);
        if (pressed_ && alive && dialog->owns(pressed_)) {
            pressed_->pressed = false;
            pressed_ = nullptr;
        }
        if (alive) dialog->closed();
        dirty_ = true;
        changed = true;
    }
    for (std::size_t i = floats_.size(); i-- > 0;) {
        auto* panel = static_cast<DialogBox*>(floats_[i]);
        bool alive = std::find(all.begin(), all.end(), panel) != all.end();
        if (alive && panel->isOpen()) continue;
        Node* back = float_before_[i];
        bool held = focused_ && alive && panel->owns(focused_);
        floats_.erase(floats_.begin() + static_cast<std::ptrdiff_t>(i));
        float_before_.erase(float_before_.begin() + static_cast<std::ptrdiff_t>(i));
        if (held) setFocus(back && (reachable(*root_, back) || inDialog(back) || floatOf(back)) ? back : nullptr);
        if (pressed_ && alive && panel->owns(pressed_)) {
            pressed_->pressed = false;
            pressed_ = nullptr;
        }
        if (alive) panel->closed();
        dirty_ = true;
        changed = true;
    }
    for (Node* node : all) {
        auto* panel = static_cast<DialogBox*>(node);
        if (panel->modal() || !panel->isOpen() || std::find(floats_.begin(), floats_.end(), node) != floats_.end()) continue;
        floats_.push_back(node);
        float_before_.push_back(focused_);
        std::vector<Node*> nodes;
        for (const NodePtr& child : panel->children) collectFocusable(*child, nodes, false);
        if (!nodes.empty()) {
            setFocus(nodes.front());
            nodes.front()->selectAll();
        }
        dirty_ = true;
        changed = true;
    }
    for (Node* node : all) {
        auto* dialog = static_cast<DialogBox*>(node);
        if (!dialog->modal() || !dialog->isOpen() || std::find(dialogs_.begin(), dialogs_.end(), node) != dialogs_.end()) continue;
        closePopups();
        aiming_ = false;
        if (pressed_) {
            pressed_->pressed = false;
            pressed_ = nullptr;
        }
        dialogs_.push_back(node);
        before_.push_back(focused_);
        std::vector<Node*> nodes;
        for (const NodePtr& child : dialog->children) collectFocusable(*child, nodes, false);
        Node* first = nodes.empty() ? dialog->closeButton() : nodes.front();
        setFocus(first);
        if (first) first->selectAll();
        dirty_ = true;
        changed = true;
    }
    return changed;
}

Node* Ui::dialogOf(const Node* node) const {
    for (auto it = dialogs_.rbegin(); it != dialogs_.rend(); ++it)
        if (static_cast<DialogBox*>(*it)->owns(node)) return *it;
    return nullptr;
}

bool Ui::inDialog(const Node* node) const { return dialogOf(node) != nullptr; }

bool Ui::wheelFloats(float x, float y, float amount) {
    for (auto it = floats_.rbegin(); it != floats_.rend(); ++it) {
        auto* panel = static_cast<DialogBox*>(*it);
        if (panel->rect.contains(x, y)) {
            panel->wheelLayer(x, y, amount);
            return true;
        }
    }
    return false;
}

Node* Ui::floatOf(const Node* node) const {
    for (auto it = floats_.rbegin(); it != floats_.rend(); ++it)
        if (static_cast<DialogBox*>(*it)->owns(node)) return *it;
    return nullptr;
}

Node* Ui::pick(float x, float y) {
    if (Node* toast = toastAt(x, y)) return toast;
    if (listOpen()) {
        if (popup_->overlayContains(x, y)) return popup_->hitOverlay(x, y);
        return popup_->rect.contains(x, y) ? popup_ : nullptr;
    }
    if (!dialogs_.empty()) {
        if (title_ && title_->rect.contains(x, y)) return title_->hit(x, y);
        return static_cast<DialogBox*>(dialogs_.back())->hitLayer(x, y);
    }
    if (bar_) {
        if (Node* found = bar_->hitOverlay(x, y)) return found;
        if (bar_->overlayContains(x, y)) return nullptr;
        if (Node* title = bar_->hit(x, y)) return title;
        if (bar_->hasOpenPopup()) return nullptr;
    }
    for (auto it = floats_.rbegin(); it != floats_.rend(); ++it) {
        auto* panel = static_cast<DialogBox*>(*it);
        if (panel->rect.contains(x, y)) return panel->hitLayer(x, y);
    }
    if (title_ && title_->rect.contains(x, y)) return title_->hit(x, y);
    if (status_ && !status_->layout.hidden && status_->rect.contains(x, y)) return status_->hit(x, y);
    return root_->hit(x, y);
}

void Ui::activate(Node* node, bool from_overlay) {
    if (node->opensPopup()) {
        if (from_overlay) return;
        bool was_open = node->open;
        closePopups();
        if (!was_open) open(node, false);
    } else {
        node->click();
        if (from_overlay) closePopups();
    }
}

void Ui::open(Node* node, bool from_overlay) {
    bool opening = node->opensPopup() && !node->open;
    if (opening && pressed_) {
        pressed_->pressed = false;
        pressed_ = nullptr;
    }
    if (from_overlay)
        openMenus()->openEntry(node);
    else
        node->openPopup();
    if (!from_overlay && !(bar_ && owns(*bar_, node))) popup_ = node;
    if (opening) layout();
    dirty_ = true;
}

void Ui::setHover(Node* node) {
    if (node == hovered_) return;
    if (hovered_) hovered_->hovered = false;
    hovered_ = node;
    if (node) node->hovered = true;
    if (auto* option = dynamic_cast<Option*>(node)) option->point();
    dirty_ = true;
}

void Ui::setFocus(Node* node) {
    if (focused_ && focused_->commit()) window_.clearComposition();
    if (node == focused_) return;
    if (focused_) focused_->focused = false;
    bool typed = focused_ && focused_->takesText();
    bool types = node && node->takesText();
    if (types && !typed) window_.startTextInput();
    if (!types) window_.stopTextInput();
    focused_ = node;
    if (node) node->focused = true;
    dirty_ = true;
}

void Ui::dropLostFocus() {
    if (focused_ && !reachable(*root_, focused_) && !(title_ && reachable(*title_, focused_)) && !(status_ && reachable(*status_, focused_)) && !inDialog(focused_) && !floatOf(focused_)) setFocus(nullptr);
}

bool Ui::focusNext(bool backwards) {
    std::vector<Node*> nodes;
    if (!dialogs_.empty()) {
        auto* dialog = static_cast<DialogBox*>(dialogs_.back());
        for (const NodePtr& child : dialog->children) collectFocusable(*child, nodes, false);
        if (Node* close = dialog->closeButton()) nodes.push_back(close);
    } else {
        if (title_) collectFocusable(*title_, nodes, true);
        collectFocusable(*root_, nodes, false);
        for (Node* panel : floats_)
            for (const NodePtr& child : panel->children) collectFocusable(*child, nodes, false);
        if (status_) collectFocusable(*status_, nodes, false);
    }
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

bool Ui::switchTabs(bool backwards) {
    std::vector<Tabs*> all;
    if (dialogs_.empty())
        collectTabs(*root_, all);
    else
        for (const NodePtr& child : dialogs_.back()->children) collectTabs(*child, all);
    if (all.empty()) return false;
    Tabs* tabs = all.front();
    for (Tabs* each : all)
        if (focused_ && owns(*each, focused_)) tabs = each;
    bool inside = focused_ && owns(*tabs, focused_);
    Node* next = tabs->move(tabs->current(), backwards ? -1 : 1);
    if (!next) return true;
    if (inside) setFocus(tabs->barHidden() ? nullptr : next);
    layout();
    dirty_ = true;
    return true;
}

void Ui::revealFocus() {
    if (!focused_) return;
    layout();
    if (!focused_) return;
    auto* dialog = static_cast<DialogBox*>(dialogOf(focused_));
    for (int i = 0; i < 16 && (dialog ? dialog->revealInside(focused_) : root_->reveal(focused_)); ++i) layout();
}

bool Ui::popupOpen() const { return (bar_ && bar_->hasOpenPopup()) || listOpen(); }

bool Ui::listOpen() const { return popup_ && popup_->open; }

void Ui::closePopups() {
    if (bar_) bar_->closePopups();
    if (popup_) popup_->closePopups();
    popup_ = nullptr;
}

bool Ui::headsForSubmenu(float x, float y) {
    Node* menus = openMenus();
    Node* node = menus ? menus->hitOverlay(x, y) : nullptr;
    const Rect* panel = node ? menus->openSibling(node) : nullptr;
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
    Node* menus = openMenus();
    if (!menus || !hovered_) return;
    if (menus->hitOverlay(x, y) == hovered_) {
        if (hovered_ != before || (hovered_->opensPopup() && !hovered_->open)) open(hovered_, true);
    } else if (menus == bar_.get() && moved && dynamic_cast<Menu*>(hovered_) && !hovered_->open) {
        bar_->closePopups();
        open(hovered_, false);
    }
}

bool Ui::aiming() const { return aiming_; }

void Ui::stopAiming() {
    if (aiming_) hover(mouse_x_, mouse_y_, false);
}

void Ui::handle(const Event& e) {
    if (inspect_key_ && e.type == EventType::KeyDown && e.key == Key::F12 && !e.ctrl && !e.alt && !e.shift) {
        if (!e.repeat) inspect_ = !inspect_;
        dirty_ = true;
        return;
    }
    if (e.type == EventType::KeyDown && e.key == Key::Alt) {
        if (!e.repeat) alt_tap_ = true;
        alt_held_ = true;
        dirty_ = true;
        return;
    }
    if (e.type == EventType::KeyUp && e.key == Key::Alt) {
        alt_held_ = false;
        if (alt_tap_ && bar_ && dialogs_.empty()) {
            if (popupOpen()) {
                closePopups();
                alt_mode_ = false;
            } else {
                alt_mode_ = !alt_mode_;
            }
        }
        alt_tap_ = false;
        dirty_ = true;
        return;
    }
    if (e.type == EventType::KeyDown) alt_tap_ = false;
    if (e.type == EventType::MouseDown && (alt_mode_ || alt_tap_)) {
        alt_mode_ = false;
        alt_tap_ = false;
        dirty_ = true;
    }
    if (inspect_ && (e.type == EventType::MouseMove || e.type == EventType::MouseLeave || e.type == EventType::MouseWheel)) dirty_ = true;
    if (syncTabs(false)) layout();
    for (Node* node : all_dialogs_)
        if (static_cast<DialogBox*>(node)->isOpen() != (std::find(dialogs_.begin(), dialogs_.end(), node) != dialogs_.end())) {
            layout();
            break;
        }
    dropLostFocus();
    bool pointer = e.type == EventType::MouseMove || e.type == EventType::MouseDown || e.type == EventType::MouseUp;
    if (pointer) mouse_inside_ = true;
    if (e.type == EventType::MouseLeave) mouse_inside_ = false;
    if (e.type == EventType::MouseMove || e.type == EventType::MouseDown || e.type == EventType::MouseUp) hover(e.x, e.y, e.type == EventType::MouseMove);
    if (e.type == EventType::MouseMove && pressed_) pressed_->drag(e.x, e.y);
    if (e.type == EventType::MouseMove && pressed_ && drag_armed_) dragOut(e.x, e.y);
    if (e.type == EventType::MouseUp && e.button == MouseButton::Left) drag_armed_ = false;
    if (e.type == EventType::MouseMove && !pressed_) aimTip(tipAt(e.x, e.y));
    if (e.type == EventType::MouseDown || e.type == EventType::MouseWheel || e.type == EventType::KeyDown) dropTip(true);
    Node* focus_before = focused_;
    switch (e.type) {
        case EventType::Close:
            requestClose(true);
            break;
        case EventType::Resize:
        case EventType::Expose:
            dirty_ = true;
            break;
        case EventType::MouseLeave:
            aiming_ = false;
            setHover(nullptr);
            aimTip(nullptr);
            break;
        case EventType::MouseDown:
            if (focused_ && focused_->commit()) window_.clearComposition();
            if (e.button == MouseButton::Left) {
                if (Node* node = pick(e.x, e.y)) {
                    if (owns(*root_, node) || (title_ && owns(*title_, node)) || (status_ && owns(*status_, node))) {
                        Node* target = node->focusTarget();
                        if (!dynamic_cast<Scroll*>(node) && !listOpen()) setFocus(target ? target : tabStop(*node, title_ && owns(*title_, node)) ? node : nullptr);
                        press_ctrl = e.ctrl;
                        node->press(e.x, e.y, e.clicks, e.shift);
                        press_ctrl = false;
                        press_x_ = e.x;
                        press_y_ = e.y;
                        drag_armed_ = true;
                    }
                    node->pressed = true;
                    pressed_ = node;
                    dirty_ = true;
                } else if (listOpen() && !popup_->overlayContains(e.x, e.y)) {
                    closePopups();
                    dirty_ = true;
                } else if (bar_ && bar_->hasOpenPopup() && !bar_->overlayContains(e.x, e.y)) {
                    bar_->closePopups();
                    dirty_ = true;
                } else if (!popupOpen() && dialogs_.empty()) {
                    setFocus(nullptr);
                }
            } else if (e.button == MouseButton::Right && popupOpen() && !(openMenus() && openMenus()->overlayContains(e.x, e.y))) {
                closePopups();
                dirty_ = true;
            }
            break;
        case EventType::KeyDown:
            if (tellKey(e)) {
                dirty_ = true;
                break;
            }
            if (e.key == Key::Escape && popupOpen()) {
                closePopups();
                aiming_ = false;
                dirty_ = true;
            } else if (e.key == Key::Escape && !dialogs_.empty()) {
                static_cast<DialogBox*>(dialogs_.back())->dismiss();
                layout();
                dirty_ = true;
            } else if (Node* panel = e.key == Key::Escape ? floatOf(focused_) : nullptr) {
                static_cast<DialogBox*>(panel)->dismiss();
                layout();
                dirty_ = true;
            } else if (mnemonicKey(e)) {
                aiming_ = false;
                break;
            } else if (e.key == Key::Tab && e.ctrl && !e.alt && !popupOpen() && switchTabs(e.shift)) {
                break;
            } else if ((e.key == Key::Menu || (e.key == Key::F10 && e.shift && !e.ctrl && !e.alt)) && !popupOpen() && contextOf(focused_)) {
                openContext(contextOf(focused_), focused_->rect.x, focused_->rect.y + focused_->rect.height);
                break;
            } else if (focused_ && (listOpen() ? focused_ == popup_ : !popupOpen()) && focused_->key(e, window_)) {
                if (Node* next = focused_ ? focused_->focusTarget() : nullptr) setFocus(next);
                if (focused_ && focused_->opensPopup() && focused_->open) popup_ = focused_;
                revealFocus();
            } else if (e.key == Key::Tab && !e.ctrl && !e.alt && !popupOpen() && focusNext(e.shift)) {
                break;
            } else if (Node* node = bar_ && !e.repeat && dialogs_.empty() ? findMenuShortcut(e) : nullptr) {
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
                if (pick(e.x, e.y) == node) activate(node, openMenus() && openMenus()->hitOverlay(e.x, e.y) == node);
                dirty_ = true;
            } else if (e.button == MouseButton::Right && !pressed_ && !popupOpen()) {
                if (auto* row = dynamic_cast<TableRow*>(pick(e.x, e.y))) {
                    row->pressRight();
                    setFocus(row->focusTarget());
                    dirty_ = true;
                }
                openContext(contextAt(e.x, e.y), e.x, e.y);
            } else if (e.button == MouseButton::Middle && !pressed_ && !popupOpen()) {
                if (TabButton* button = tabButtonOf(pick(e.x, e.y))) button->requestClose();
            }
            break;
        case EventType::MouseWheel: {
            wheel_sideways = e.shift;
            wheel_zoom = e.ctrl;
            float amount = -e.dy * kScrollStep;
            bool moved = listOpen() ? popup_->wheel(e.x, e.y, amount) : !dialogs_.empty() ? static_cast<DialogBox*>(dialogs_.back())->wheelLayer(e.x, e.y, amount) : !popupOpen() && wheelFloats(e.x, e.y, amount) ? true : !popupOpen() && root_->wheel(e.x, e.y, amount);
            wheel_sideways = false;
            wheel_zoom = false;
            if (moved) {
                layout();
                if (!pressed_) hover(e.x, e.y, false);
            }
            break;
        }
        case EventType::Text:
            if (focused_ && !popupOpen()) {
                focused_->insertText(e.text);
                revealFocus();
            }
            break;
        case EventType::Compose:
            if (focused_ && !popupOpen()) focused_->compose(e.text);
            break;
        case EventType::Drop:
            drop(e);
            break;
        default:
            break;
    }
    if (e.type == EventType::KeyDown && focused_ != focus_before) aimTip(focused_ ? wrapperOwning(*root_, focused_, true) : nullptr);
    if (syncTabs(true)) layout();
    if (!asks_.empty()) {
        layout();
        finishAsks();
    }
    if (pointer || e.type == EventType::MouseLeave) updateCursor();
}

std::vector<const Node*> Ui::pathAt(float x, float y) {
    std::vector<const Node*> path;
    if (Node* toast = toastAt(x, y))
        path.push_back(toast);
    else {
        const Node* menu = listOpen() ? popup_->hitOverlay(x, y) : bar_ ? bar_->hitOverlay(x, y) : nullptr;
        if (menu)
            path.push_back(menu);
        else if (!dialogs_.empty() && !(title_ && title_->rect.contains(x, y))) {
            if (Node* node = pick(x, y)) path.push_back(node);
        } else if (bar_ && bar_->rect.contains(x, y))
            findPath(*bar_, x, y, path);
        else if (title_ && title_->rect.contains(x, y))
            findPath(*title_, x, y, path);
        else if (status_ && !status_->layout.hidden && status_->rect.contains(x, y) && !popupOpen())
            findPath(*status_, x, y, path);
        else if (!popupOpen())
            findPath(*root_, x, y, path);
    }
    if (!path.empty() && !listOpen())
        if (Node* picked = pick(x, y); picked && picked->part_name && picked != path.back()) path.push_back(picked);
    return path;
}

void Ui::updateCursor() {
    if (pressed_) return;
    std::vector<const Node*> path;
    if (mouse_inside_) path = pathAt(mouse_x_, mouse_y_);
    Cursor next = path.empty() ? Cursor::Default : path.back()->defaultCursor();
    if (!path.empty() && path.back()->disabled) next = Cursor::Default;
    for (auto it = path.rbegin(); it != path.rend(); ++it)
        if ((*it)->look.cursor) {
            next = *(*it)->look.cursor;
            break;
        }
    cursor_ = next;
    window_.setCursor(next);
}

bool Ui::changed() const {
    if (tipDue()) return true;
    if (toasts_ && !toasts_->children.empty()) {
        if (toasts_->needsPaint()) return true;
        double wait = toastWait();
        if (wait == 0) return true;
    }
    if (dirty_ || root_->needsPaint() || (title_ && title_->needsPaint()) || (bar_ && bar_->needsPaint()) || (status_ && status_->needsPaint())) return true;
    for (const Node* dialog : all_dialogs_)
        if (dialog->needsPaint()) return true;
    return false;
}

bool Ui::needsRedraw() const { return animation_.active || changed(); }

bool Ui::animating() const { return animation_.active; }

Cursor Ui::cursor() const { return cursor_; }

void Ui::setClock(std::function<double()> milliseconds) { clock_ = milliseconds ? std::move(milliseconds) : steadyTime; }

void Ui::paint() {
    tellCursors();
    dropLostFocus();
    animation_.active = false;
    layout();
    if (focused_ && focused_->takesText()) {
        Rect c = focused_->caret();
        if (c.x != text_area_.x || c.y != text_area_.y || c.height != text_area_.height) {
            text_area_ = c;
            window_.setTextArea(c.x, c.y, c.width, c.height);
        }
    }
    window_.setFrameLook(frameLook());
    list_.clear();
    const Node& content = *root_->children.front();
    TextStyle start = style_;
    start.animation = animation_.enabled ? &animation_ : nullptr;
    TextStyle base = content.styled(start);
    if (start.animation && content.look.color) base.color = glideText(content, *base.color, animation_);
    start.scrollbar = base.scrollbar;
    if (content.look.gradient) {
        Size view = window_.size();
        list_.gradient(0, 0, static_cast<float>(view.width), static_cast<float>(view.height), content.look.gradient, BoxShape{});
    }
    if (content.look.image) {
        Size view = window_.size();
        float width = static_cast<float>(view.width);
        float height = static_cast<float>(view.height);
        list_.image(0, 0, width, height, content.look.image, placeImage(*content.look.image, content.look.image_fit, 0, 0, width, height), BoxShape{});
    }
    if (menu_keys_ && !popupOpen()) menu_keys_ = false;
    show_mnemonics = alt_held_ || alt_mode_ || menu_keys_;
    root_->paint(list_, start);
    if (status_) status_->draw(list_, base);
    if (title_) title_->draw(list_, base);
    if (bar_) bar_->draw(list_, base);
    for (const Node* panel : floats_) static_cast<const DialogBox*>(panel)->paintLayer(list_, start);
    for (const Node* dialog : dialogs_) static_cast<const DialogBox*>(dialog)->paintLayer(list_, start);
    if (listOpen()) {
        root_->paintOverlay(list_, start);
        if (title_) title_->paintOverlay(list_, base);
        if (status_) status_->paintOverlay(list_, base);
    }
    if (bar_) bar_->paintOverlay(list_, base);
    if (toasts_) toasts_->draw(list_, base);
    if (tip_open_) static_cast<const Tooltip*>(tip_)->paintTip(list_, start);
    if (inspect_) paintInspector();
    show_mnemonics = false;
    Color back = kBackground;
    std::optional<Color> own = content.look.background;
    if (start.animation) own = glideBackground(content, own.value_or(kBackground), animation_);
    if (own) back = mix(back, *own, static_cast<float>(own->a) / 255);
    renderer_.fill(back.r, back.g, back.b, back.a);
    renderer_.draw(list_);
    renderer_.show();
    root_->synced();
    if (title_) title_->synced();
    if (status_) status_->synced();
    if (toasts_) toasts_->synced();
    if (bar_) bar_->synced();
    dirty_ = false;
    updateCursor();
}

void Ui::inspect(bool on) {
    inspect_ = on;
    inspect_key_ = on;
    dirty_ = true;
}

void Ui::paintInspector() {
    if (!mouse_inside_) return;
    std::vector<const Node*> found = pathAt(mouse_x_, mouse_y_);
    if (found.empty()) return;
    const Node& node = *found.back();
    std::vector<const Node*> chain;
    const Node& content = *root_->children.front();
    for (const Node* bar : {title_.get(), bar_.get(), status_.get(), toasts_.get()})
        if (bar && chain.empty() && chainTo(*bar, &node, chain)) chain.insert(chain.begin(), &content);
    if (chain.empty() && chainTo(*root_, &node, chain)) {
        chain.erase(chain.begin());
        if (chain.empty() || chain.front() != &content) chain.insert(chain.begin(), &content);
    }
    if (chain.empty()) chain.push_back(&node);
    std::vector<const Node*> css;
    std::string selector;
    for (std::size_t i = 0; i + 1 < chain.size(); ++i) {
        const Node& n = *chain[i];
        std::string_view kind = n.type();
        if (kind.empty() || kind == "tooltip") continue;
        if (kind == "contextmenu" && !n.children.empty() && chain[i + 1] == n.children.front().get()) continue;
        css.push_back(&n);
        selector += selectorOf(n) + (chain[i + 1]->part_name ? "" : " > ");
    }
    selector += selectorOf(node);

    TextStyle ts = style_;
    ts.size = 12;
    ts.bold = false;
    if (!hasFont(ts)) return;
    Size view = window_.size();
    const Rect& r = node.rect;
    Edges b = node.border();
    Edges p = node.padding();
    list_.rect(r.x, r.y, r.width, r.height, Color{59, 108, 246, 40});
    list_.rect(r.x + b.left + p.left, r.y + b.top + p.top, std::max(0.f, r.width - b.left - b.right - p.left - p.right), std::max(0.f, r.height - b.top - b.bottom - p.top - p.bottom), Color{59, 108, 246, 50});
    BoxShape outline;
    for (float& side : outline.border) side = 1;
    list_.box(r.x, r.y, r.width, r.height, Color{59, 108, 246, 255}, outline);

    std::vector<std::pair<std::string, Color>> lines;
    Color plain{230, 232, 236, 255};
    Color dim{150, 155, 165, 255};
    Color rule_color{130, 170, 255, 255};
    lines.push_back({selector, Color{255, 255, 255, 255}});
    lines.push_back({formatNumber(r.x) + ", " + formatNumber(r.y) + "   " + formatNumber(r.width) + " x " + formatNumber(r.height), plain});
    lines.push_back({"padding " + edgesText(p) + "   border " + edgesText(b) + "   font-size " + formatNumber(node.font_size), plain});
    std::string colors;
    if (node.look.color) colors += "color " + hexColor(*node.look.color) + "   ";
    if (node.look.background) colors += "background " + hexColor(*node.look.background);
    if (!colors.empty()) lines.push_back({colors, plain});
    for (const ExplainedRule& rule : sheet_->explain(css, node)) {
        if (rule.base) {
            lines.push_back({rule.selector + "   built-in", dim});
            continue;
        }
        lines.push_back({rule.selector + "   " + (rule.file.empty() ? "style" : rule.file) + ":" + std::to_string(rule.line), rule_color});
        for (const auto& [name, value] : rule.values) lines.push_back({"  " + name + ": " + value + ";", plain});
    }

    float pad = 8;
    float step = std::ceil(textHeight(ts) + 2);
    float most_w = std::max(80.f, std::min(520.f, static_cast<float>(view.width) - 16 - pad * 2));
    std::size_t room = static_cast<std::size_t>(std::max(3.f, (static_cast<float>(view.height) * 0.6f - pad * 2) / step));
    if (lines.size() > room) {
        lines.resize(room);
        lines.back() = {"...", dim};
    }
    float width = 0;
    for (auto& [text, color] : lines) {
        TextLine line = shortenLine(ts, text, most_w);
        text = line.text;
        width = std::max(width, line.width);
    }
    float height = static_cast<float>(lines.size()) * step + pad * 2;
    float x = 8;
    float y = mouse_y_ > static_cast<float>(view.height) / 2 ? 8 : static_cast<float>(view.height) - height - 8;
    BoxShape panel;
    for (float& corner : panel.radius) corner = 6;
    list_.box(x, y, width + pad * 2, height, Color{20, 22, 28, 235}, panel);
    for (std::size_t i = 0; i < lines.size(); ++i) list_.text(*ts.font, x + pad, y + pad + static_cast<float>(i) * step, lines[i].first, ts.size, lines[i].second);
}

bool Ui::closed() const { return closed_; }

void Ui::close() { closed_ = true; }

bool Ui::requestClose(bool user) {
    if (closed_) return true;
    if (asking_close_) return false;
    if (user)
        for (const auto& a : asks_)
            if (!a->finished) return false;
    if (on_close_request_) {
        asking_close_ = true;
        std::function<void()> function = on_close_request_;
        function();
        asking_close_ = false;
        dirty_ = true;
        return closed_;
    }
    closed_ = true;
    return true;
}

void Ui::showAsk(std::string text, std::vector<std::string> buttons, std::function<void(int)> done) {
    if (buttons.empty()) buttons.push_back("OK");
    auto a = std::make_unique<Ask>();
    Ask* ask = a.get();
    ask->cancel = static_cast<int>(buttons.size()) - 1;
    ask->done = std::move(done);
    NodePtr row = makeRow();
    row->names.push_back("buttons");
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        NodePtr b = makeButton(nullptr, {[text = buttons[i]] { return text; }}, [ask, i] {
            ask->picked = static_cast<int>(i);
            ask->open = false;
        });
        if (i == 0) b->names.push_back("default");
        addChild(*row, std::move(b));
    }
    NodePtr message = makeLabel({[text = std::move(text)] { return text; }});
    message->names.push_back("message");
    NodePtr body = makeColumn();
    addChild(*body, std::move(message));
    addChild(*body, std::move(row));
    NodePtr box = makeDialog(ask->open, {}, std::move(body), [ask] { ask->finished = true; });
    box->names.push_back("ask");
    ask->node = box.get();
    addChild(*root_->children.front(), std::move(box));
    asks_.push_back(std::move(a));
    layout();
    dirty_ = true;
}

std::string Ui::getClipboard() const { return window_.clipboard(); }

void Ui::setClipboard(const std::string& text) { window_.setClipboard(text); }

std::string Ui::getWindowState() const { return window_.state(); }

bool Ui::setWindowState(const std::string& state) {
    bool ok = window_.restoreState(state);
    if (ok) {
        layout();
        dirty_ = true;
    }
    return ok;
}

bool Ui::mnemonicKey(const Event& e) {
    bool letter = (e.key >= Key::A && e.key <= Key::Z) || (e.key >= Key::Num0 && e.key <= Key::Num9);
    if (Node* menus = openMenus()) {
        if (!letter || e.ctrl) return false;
        Node* current = menus;
        for (bool deeper = true; deeper;) {
            deeper = false;
            for (const NodePtr& child : current->children)
                if (child->open && dynamic_cast<Menu*>(child.get())) {
                    current = child.get();
                    deeper = true;
                    break;
                }
        }
        if (current == bar_.get()) return false;
        for (const NodePtr& child : current->children) {
            if (child->mnemonic != e.key || !child->isEnabled() || child->layout.hidden) continue;
            if (child->opensPopup())
                open(child.get(), true);
            else
                activate(child.get(), true);
            dirty_ = true;
            return true;
        }
        return true;
    }
    if (!bar_ || !dialogs_.empty() || e.ctrl) return false;
    if (e.key == Key::Escape && alt_mode_) {
        alt_mode_ = false;
        dirty_ = true;
        return true;
    }
    if (!letter || !(e.alt || alt_mode_) || e.repeat) return false;
    if (e.alt && findMenuShortcut(e)) return false;
    for (const NodePtr& child : bar_->children) {
        if (child->mnemonic != e.key || !child->isEnabled() || child->layout.hidden || !child->opensPopup()) continue;
        alt_mode_ = false;
        activate(child.get(), false);
        menu_keys_ = true;
        dirty_ = true;
        return true;
    }
    if (!alt_mode_) return false;
    alt_mode_ = false;
    dirty_ = true;
    return true;
}

void Ui::drop(const Event& e) {
    std::vector<const Node*> path;
    if (!dialogs_.empty()) {
        for (const NodePtr& child : dialogs_.back()->children)
            if (path.empty()) findPath(*child, e.x, e.y, path);
    } else if (title_ && !title_->layout.hidden && title_->rect.contains(e.x, e.y))
        findPath(*title_, e.x, e.y, path);
    else if (bar_ && bar_->rect.contains(e.x, e.y))
        findPath(*bar_, e.x, e.y, path);
    else if (status_ && !status_->layout.hidden && status_->rect.contains(e.x, e.y))
        findPath(*status_, e.x, e.y, path);
    else
        findPath(*root_, e.x, e.y, path);
    std::function<void(const std::vector<std::string>&)> target;
    for (auto it = path.rbegin(); it != path.rend() && !target; ++it)
        if ((*it)->on_drop && !(*it)->disabled) target = (*it)->on_drop;
    if (!target && dialogs_.empty()) target = on_drop_;
    if (!target) return;
    target(e.files);
    dirty_ = true;
}

void Ui::finishAsks() {
    for (std::size_t i = 0; i < asks_.size();) {
        if (!asks_[i]->finished) {
            ++i;
            continue;
        }
        std::unique_ptr<Ask> a = std::move(asks_[i]);
        asks_.erase(asks_.begin() + static_cast<std::ptrdiff_t>(i));
        Node& content = *root_->children.front();
        if (hovered_ && owns(*a->node, hovered_)) setHover(nullptr);
        if (pressed_ && owns(*a->node, pressed_)) pressed_ = nullptr;
        if (focused_ && owns(*a->node, focused_)) setFocus(nullptr);
        if (tip_ && owns(*a->node, tip_)) {
            tip_ = nullptr;
            tip_open_ = false;
        }
        if (popup_ && owns(*a->node, popup_)) popup_ = nullptr;
        for (auto it = content.children.begin(); it != content.children.end(); ++it)
            if (it->get() == a->node) {
                content.children.erase(it);
                break;
            }
        all_dialogs_.erase(std::remove(all_dialogs_.begin(), all_dialogs_.end(), a->node), all_dialogs_.end());
        layout();
        dirty_ = true;
        if (a->done) a->done(a->picked >= 0 ? a->picked : a->cancel);
        i = 0;
    }
}

void Ui::post(std::function<void()> function) { mail_(std::move(function)); }

Poster Ui::poster() const { return mail_; }

void Ui::runPosts() {
    std::vector<std::function<void()>> list;
    {
        std::lock_guard<std::mutex> lock(mail_.box_->mutex);
        list.swap(mail_.box_->list);
        mail_.box_->woken = false;
    }
    for (std::function<void()>& function : list) {
        if (closed_) break;
        function();
        dirty_ = true;
    }
}

void Ui::tellClosed() {
    if (!closed_ || close_told_) return;
    close_told_ = true;
    std::vector<std::function<void()>> dropped;
    {
        std::lock_guard<std::mutex> lock(mail_.box_->mutex);
        mail_.box_->alive = false;
        dropped.swap(mail_.box_->list);
    }
    auto states = std::move(states_);
    states_.clear();
}

const DrawList& Ui::drawList() const { return list_; }

void Ui::addTimer(int milliseconds, std::function<void()> function) {
    if (!function) return;
    double interval = std::max(1, milliseconds);
    timers_.push_back({interval, steadyTime() + interval, std::move(function)});
}

void Ui::runTimers() {
    double now = steadyTime();
    for (std::size_t i = 0, count = timers_.size(); i < count && !closed_; ++i) {
        if (now < timers_[i].next) continue;
        timers_[i].next += timers_[i].interval;
        if (timers_[i].next <= now) timers_[i].next = now + timers_[i].interval;
        std::function<void()> function = timers_[i].function;
        function();
    }
}

void Ui::useDefaultFont() {
    if (style_.font) return;
    if (!fonts_->regular_tried) {
        fonts_->regular_tried = true;
        if (!fonts_->regular.loadDefault()) std::fprintf(stderr, "cx::gui: %s\n", fonts_->regular.error().c_str());
    }
    if (fonts_->regular.ok()) setFont(fonts_->regular, style_.size);
}

void Ui::start() {
    useDefaultFont();
    paint();
    painted_ = steadyTime();
    aim_end_ = 0;
    for (Timer& timer : timers_) timer.next = painted_ + timer.interval;
}

double Ui::waitTime() const {
    double now = steadyTime();
    double wait = -1;
    if (aiming_) wait = std::max(0.0, aim_end_ - now);
    if (animation_.active) wait = std::min(aiming_ ? wait : kFrameMs, std::max(0.0, painted_ + kFrameMs - now));
    if (watch_) {
        double check = std::max(0.0, watch_->next - now);
        wait = wait < 0 ? check : std::min(wait, check);
    }
    for (const Timer& timer : timers_) {
        double left = std::max(0.0, timer.next - now);
        wait = wait < 0 ? left : std::min(wait, left);
    }
    if (tip_ && !tip_open_ && !tip_blocked_) {
        double left = std::max(0.0, tip_due_ - clock_());
        wait = wait < 0 ? left : std::min(wait, left);
    }
    if (double left = toastWait(); left >= 0) wait = wait < 0 ? left : std::min(wait, left);
    return wait;
}

void Ui::tick() {
    if (closed_) return;
    if (aiming_ && steadyTime() >= aim_end_) stopAiming();
    runPosts();
    if (closed_) return;
    runTimers();
    if (!asks_.empty()) {
        layout();
        finishAsks();
    }
    if (closed_) return;
    if (syncTabs(true)) layout();
    checkStyle();
    if (changed() || (animation_.active && steadyTime() >= painted_ + kFrameMs)) {
        paint();
        painted_ = steadyTime();
    }
}

void Ui::run() {
    if (app_) {
        app_->run();
        return;
    }
    start();
    Event e;
    while (!closed_) {
        double wait = waitTime();
        if (wait < 0 ? window_.waitEvent(e) : window_.waitEvent(e, static_cast<int>(std::ceil(wait)))) {
            handle(e);
            while (!closed_ && window_.pollEvent(e)) handle(e);
            aim_end_ = steadyTime() + kAimDelayMs;
        } else if (wait < 0) {
            break;
        }
        tick();
    }
    tellClosed();
}

namespace {

std::uint64_t& treeCounter() {
    static std::uint64_t counter = 1;
    return counter;
}

}  // namespace

void detail::bumpTree() { ++treeCounter(); }

std::uint64_t detail::treeVersion() { return treeCounter(); }

struct detail::TabList {
    struct Entry {
        std::string text;
        bool dirty = false;
        std::string data = {};
    };
    std::vector<std::shared_ptr<Entry>> entries;
    int index = 0;
    std::uintptr_t version = 1;
    std::function<void(int)> close_request;
};

NodePtr tabBar(Attrs attrs, std::vector<std::string> tabs, int index) {
    auto list = std::make_shared<TabList>();
    for (std::string& text : tabs) list->entries.push_back(std::make_shared<TabList::Entry>(TabList::Entry{std::move(text)}));
    list->index = index;
    TabList* at = list.get();
    TabSource source;
    source.size = [at] { return at->entries.size(); };
    source.data = [at] { return reinterpret_cast<const void*>(at->version); };
    source.make = [at](std::size_t i) -> NodePtr {
        std::shared_ptr<TabList::Entry> entry = at->entries[i];
        auto page = std::make_unique<TabPage>(nullptr, std::vector<LabelPart>{[entry] { return entry->text; }}, nullptr);
        page->setClosable([at, entry] {
            auto found = std::find(at->entries.begin(), at->entries.end(), entry);
            if (found == at->entries.end()) return;
            if (at->close_request) {
                std::function<void(int)> ask = at->close_request;
                ask(static_cast<int>(found - at->entries.begin()));
                return;
            }
            at->entries.erase(found);
            ++at->version;
        });
        page->setDirty(&entry->dirty);
        page->own = entry;
        return NodePtr(std::move(page));
    };
    auto node = std::make_unique<Tabs>(at->index, std::move(source), nullptr, TabsMode::BarOnly);
    node->own = list;
    node->values.index = &at->index;
    node->values.tab_list = at;
    return done(std::move(node), attrs);
}

namespace {

void editBox(Node* node, Key key) {
    if (node) node->editCommand(key);
}

bool editHas(Node* node, unsigned bit) { return node && (node->editState() & bit) != 0; }

TabList* tabList(Node* node) { return node ? node->values.tab_list : nullptr; }

TabList::Entry* tabEntry(Node* node, int index) {
    TabList* list = tabList(node);
    if (!list || index < 0 || index >= static_cast<int>(list->entries.size())) return nullptr;
    return list->entries[static_cast<std::size_t>(index)].get();
}

bool isKind(const Node* node, std::string_view kind) { return node && node->type() == kind; }

}  // namespace

TextArea::operator bool() const { return node() != nullptr; }

void TextArea::undo() const { editBox(node(), Key::Z); }

void TextArea::redo() const { editBox(node(), Key::Y); }

void TextArea::cut() const { editBox(node(), Key::X); }

void TextArea::copy() const { editBox(node(), Key::C); }

void TextArea::paste() const { editBox(node(), Key::V); }

void TextArea::selectAll() const { editBox(node(), Key::A); }

int TextArea::getZoom() const { return node() ? node()->zoomPercent() : 0; }

void TextArea::setZoom(int percent) const {
    if (node()) node()->setZoomPercent(percent);
}

std::string TextArea::getText() const { return node() && node()->values.text ? *node()->values.text : std::string(); }

void TextArea::setText(std::string text) const {
    Node* box = node();
    if (!box || !box->values.text) return;
    if (*box->values.text != text) {
        if (!box->values.text->empty()) selectAll();
        box->replaceText(text);
    }
    box->markSaved();
}

void TextArea::setSaved() const {
    if (node()) node()->markSaved();
}

bool TextArea::getModified() const { return node() && node()->unsaved(); }

std::string TextArea::getSelection() const { return node() ? node()->selection() : std::string(); }

bool TextArea::canUndo() const { return editHas(node(), 2); }

bool TextArea::canRedo() const { return editHas(node(), 4); }

bool TextArea::find(const std::string& text, FindOptions options) const { return node() && node()->findText(text, options); }

void TextArea::replace(const std::string& text) const {
    if (node()) node()->replaceText(text);
}

int TextArea::replaceAll(const std::string& find, const std::string& with, FindOptions options) const { return node() ? node()->replaceAllText(find, with, options) : 0; }

int TextArea::getLineCount() const { return node() ? node()->textLines() : 0; }

int TextArea::getCursorLine() const { return node() ? node()->caretLine() : 0; }

int TextArea::getCursorColumn() const { return node() ? node()->caretColumn() : 0; }

bool TextArea::goToLine(int line) const { return node() && node()->moveToLine(line); }

void TextArea::setWordWrap(bool on) const {
    if (node()) node()->setWrapping(on);
}

void TextArea::setFont(const std::string& family) const {
    if (node()) node()->setFontFamily(family);
}

void TextArea::setFontSize(int size) const {
    if (node()) node()->setFontPixels(size);
}

std::string TextArea::getFont() const { return node() ? node()->fontFamily() : std::string(); }

int TextArea::getFontSize() const { return node() ? node()->fontPixels() : 0; }

Editor::operator bool() const { return node() != nullptr; }

void Editor::undo() const { editBox(node(), Key::Z); }

void Editor::redo() const { editBox(node(), Key::Y); }

void Editor::cut() const { editBox(node(), Key::X); }

void Editor::copy() const { editBox(node(), Key::C); }

void Editor::paste() const { editBox(node(), Key::V); }

void Editor::selectAll() const { editBox(node(), Key::A); }

std::string Editor::getSelection() const { return node() ? node()->selection() : std::string(); }

bool Editor::canUndo() const { return editHas(node(), 2); }

bool Editor::canRedo() const { return editHas(node(), 4); }

bool Editor::find(const std::string& text, FindOptions options) const { return node() && node()->findText(text, options); }

void Editor::replace(const std::string& text) const {
    if (node()) node()->replaceText(text);
}

int Editor::replaceAll(const std::string& find, const std::string& with, FindOptions options) const { return node() ? node()->replaceAllText(find, with, options) : 0; }

int Editor::getCursorLine() const { return node() ? node()->caretLine() : 0; }

int Editor::getCursorColumn() const { return node() ? node()->caretColumn() : 0; }

bool Editor::goToLine(int line) const { return node() && node()->moveToLine(line); }

Input::operator bool() const { return node() != nullptr; }

void Input::undo() const { editBox(node(), Key::Z); }

void Input::redo() const { editBox(node(), Key::Y); }

void Input::cut() const { editBox(node(), Key::X); }

void Input::copy() const { editBox(node(), Key::C); }

void Input::paste() const { editBox(node(), Key::V); }

void Input::selectAll() const { editBox(node(), Key::A); }

std::string Input::getSelection() const { return node() ? node()->selection() : std::string(); }

bool Input::canUndo() const { return editHas(node(), 2); }

bool Input::canRedo() const { return editHas(node(), 4); }

bool Input::find(const std::string& text, FindOptions options) const { return node() && node()->findText(text, options); }

void Input::replace(const std::string& text) const {
    if (node()) node()->replaceText(text);
}

int Input::replaceAll(const std::string& find, const std::string& with, FindOptions options) const { return node() ? node()->replaceAllText(find, with, options) : 0; }

void Input::setFont(const std::string& family) const {
    if (node()) node()->setFontFamily(family);
}

void Input::setFontSize(int size) const {
    if (node()) node()->setFontPixels(size);
}

TabBar::operator bool() const { return node() != nullptr; }

void TabBar::add(std::string title) const {
    TabList* list = tabList(node());
    if (!list) return;
    list->entries.push_back(std::make_shared<TabList::Entry>(TabList::Entry{std::move(title)}));
    list->index = static_cast<int>(list->entries.size()) - 1;
    ++list->version;
}

void TabBar::remove(int index) const {
    TabList* list = tabList(node());
    if (!tabEntry(node(), index)) return;
    list->entries.erase(list->entries.begin() + index);
    int count = static_cast<int>(list->entries.size());
    if (list->index > index)
        --list->index;
    else if (list->index == index)
        list->index = std::max(0, std::min(index, count - 1));
    ++list->version;
}

void TabBar::close(int index) const {
    if (tabEntry(node(), index)) static_cast<Tabs*>(node())->requestClose(index);
}

int TabBar::getCount() const {
    TabList* list = tabList(node());
    return list ? static_cast<int>(list->entries.size()) : 0;
}

std::string TabBar::getTitle(int index) const {
    TabList::Entry* entry = tabEntry(node(), index);
    return entry ? entry->text : std::string();
}

void TabBar::setTitle(int index, std::string title) const {
    if (TabList::Entry* entry = tabEntry(node(), index)) entry->text = std::move(title);
}

void TabBar::setDirty(int index, bool dirty) const {
    if (TabList::Entry* entry = tabEntry(node(), index)) entry->dirty = dirty;
}

bool TabBar::getDirty(int index) const {
    TabList::Entry* entry = tabEntry(node(), index);
    return entry && entry->dirty;
}

std::string TabBar::getData(int index) const {
    TabList::Entry* entry = tabEntry(node(), index);
    return entry ? entry->data : std::string();
}

void TabBar::setData(int index, std::string data) const {
    if (TabList::Entry* entry = tabEntry(node(), index)) entry->data = std::move(data);
}

Pages::operator bool() const { return node() != nullptr; }

int Pages::getCurrent() const {
    auto* tabs = static_cast<Tabs*>(node());
    return tabs ? tabs->current() : -1;
}

int Pages::getCount() const {
    auto* tabs = static_cast<Tabs*>(node());
    return tabs ? tabs->count() : 0;
}

void Pages::add(NodePtr page) const {
    auto* tabs = static_cast<Tabs*>(node());
    if (!tabs) return;
    tabs->putPages([&] {
        std::vector<NodePtr> one;
        one.push_back(std::move(page));
        return one;
    }());
    bumpTree();
    if (ui_) ui_->dirty_ = true;
}

void Pages::remove(int index) const {
    auto* tabs = static_cast<Tabs*>(node());
    if (!tabs || index < 0 || index >= tabs->count()) return;
    std::vector<NodePtr> all = tabs->takePages();
    if (ui_) ui_->forget(all[static_cast<std::size_t>(index)].get());
    all.erase(all.begin() + index);
    int current = tabs->current();
    tabs->putPages(std::move(all));
    if (node()->values.index) {
        int& value = *node()->values.index;
        int count = tabs->count();
        if (value > index)
            --value;
        else if (value == index)
            value = count == 0 ? -1 : std::min(index, count - 1);
        (void)current;
    }
    if (ui_) ui_->dirty_ = true;
}

TextArea Pages::findTextarea(int index) const {
    auto* tabs = static_cast<Tabs*>(node());
    if (!tabs || index < 0 || index >= tabs->count()) return TextArea();
    Node* found = firstOfType(*tabs->children[static_cast<std::size_t>(index) + 1], "textarea");
    if (!found && ui_) ui_->problem("page " + std::to_string(index) + " of '" + node()->id + "' has no textarea");
    return TextArea(linkTo(found));
}

TextArea Pages::findTextarea(std::nullptr_t) const { return findTextarea(getCurrent()); }

void Ui::problem(const std::string& message) const {
    if (std::find(problems_.begin(), problems_.end(), message) == problems_.end()) problems_.push_back(message);
}

namespace {

void collectIdMap(Node& node, std::unordered_map<std::string, Node*>& map, std::vector<std::string>& twice) {
    if (!node.id.empty()) {
        auto [it, fresh] = map.emplace(node.id, &node);
        if (!fresh && it->second != &node && std::find(twice.begin(), twice.end(), node.id) == twice.end()) twice.push_back(node.id);
    }
    for (const NodePtr& child : node.children) collectIdMap(*child, map, twice);
}

}  // namespace

Node* Ui::lookup(const std::string& id, const char* need, bool quiet) {
    if (ids_version_ != treeVersion()) {
        ids_.clear();
        duplicate_ids_.clear();
        for (const NodePtr* tree : {&root_, &title_, &bar_, &status_})
            if (*tree) collectIdMap(**tree, ids_, duplicate_ids_);
        for (const std::string& name : duplicate_ids_) ids_.erase(name);
        ids_version_ = treeVersion();
    }
    auto found = ids_.find(id);
    if (found == ids_.end()) {
        if (quiet) return nullptr;
        if (std::find(duplicate_ids_.begin(), duplicate_ids_.end(), id) != duplicate_ids_.end())
            problem("the id '" + id + "' is used by more than one widget");
        else
            problem("no widget has the id '" + id + "'");
        return nullptr;
    }
    if (need && !isKind(found->second, need)) {
        problem("'" + id + "' is a " + std::string(found->second->type()) + ", not a " + need);
        return nullptr;
    }
    return found->second;
}

void Ui::forget(const Node* page) {
    if (!page) return;
    forgetInside([page](const Node* node) { return node && owns(*page, node); });
    bumpTree();
}

namespace {

const char* eventName(int event) {
    static const char* const names[] = {"click", "change", "submit", "open", "close", "zoom"};
    return names[event];
}

}  // namespace

void Ui::bind(const std::string& id, On event, std::function<void()> function) {
    if (id == "window") {
        if (event == On::Close) {
            on_close_request_ = std::move(function);
            return;
        }
        problem(std::string("the window has no ") + eventName(static_cast<int>(event)) + " event");
        return;
    }
    Node* node = lookup(id);
    if (!node) return;
    if (auto& numbered = node->user_index[static_cast<int>(event)]) *numbered = nullptr;
    std::shared_ptr<std::function<void()>>& slot = node->user_on[static_cast<int>(event)];
    if (slot) {
        *slot = std::move(function);
        return;
    }
    auto fresh = std::make_shared<std::function<void()>>(std::move(function));
    auto call = [fresh] {
        std::function<void()> f = *fresh;
        if (f) f();
    };
    bool ok = false;
    if (event == On::Click) ok = node->addOnClick(call);
    if (event == On::Change) {
        if (isKind(node, "pages"))
            ok = node->addOnPageChange([call](int) { call(); });
        else
            ok = node->addOnChange(call);
    }
    if (event == On::Submit) ok = node->addOnSubmit(call);
    if (event == On::Close) ok = node->addOnClose(call);
    if (event == On::Open) ok = node->addOnOpen(call);
    if (event == On::Zoom) ok = isKind(node, "pages") ? node->addOnPageZoom([call](int) { call(); }) : node->addOnZoom(call);
    if (ok) slot = fresh;
    if (!ok) problem("'" + id + "' (" + std::string(node->type()) + ") has no " + eventName(static_cast<int>(event)) + " event" + (event == On::Close || event == On::Open ? " without a number" : ""));
}

void Ui::bindIndex(const std::string& id, On event, std::function<void(int)> function) {
    Node* node = lookup(id);
    if (!node) return;
    bool ok = false;
    if ((event == On::Open && node->values.index) || (event == On::Zoom && isKind(node, "pages"))) {
        if (auto& plain = node->user_on[static_cast<int>(event)]) *plain = nullptr;
        std::shared_ptr<std::function<void(int)>>& slot = node->user_index[static_cast<int>(event)];
        if (slot) {
            *slot = std::move(function);
            return;
        }
        auto fresh = std::make_shared<std::function<void(int)>>(std::move(function));
        if (event == On::Open) {
            int* index = node->values.index;
            ok = node->addOnOpen([fresh, index] {
                std::function<void(int)> f = *fresh;
                if (f) f(*index);
            });
        } else {
            ok = node->addOnPageZoom([fresh](int page) {
                std::function<void(int)> f = *fresh;
                if (f) f(page);
            });
        }
        if (ok) slot = fresh;
    }
    if (event == On::Click)
        if (auto* list = dynamic_cast<ItemList*>(node)) {
            node->user_on[static_cast<int>(On::Click)] = nullptr;
            list->on_pick = std::move(function);
            ok = true;
        }
    if (event == On::Close)
        if (TabList* list = tabList(node)) {
            list->close_request = std::move(function);
            ok = true;
        }
    if (!ok) problem("'" + id + "' (" + std::string(node->type()) + ") has no " + eventName(static_cast<int>(event)) + " event that passes a number");
}

void Ui::bindCursor(const std::string& id, std::function<void(int)> function) {
    Node* node = lookup(id);
    if (!node) return;
    bool pages = isKind(node, "pages");
    if (!pages && node->cursorAt() == static_cast<std::size_t>(-1)) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no cursor event");
        return;
    }
    std::shared_ptr<Link> link = linkTo(node);
    for (CursorWatch& watch : cursor_watch_)
        if (watch.link == link) {
            watch.function = std::move(function);
            return;
        }
    CursorWatch watch{link, pages, node->cursorAt(), -1, nullptr, std::move(function)};
    if (pages) {
        auto* tabs = static_cast<Tabs*>(node);
        watch.shown = tabs->count() == 0 ? -1 : tabs->current();
        watch.shown_page = watch.shown < 0 ? nullptr : tabs->children[static_cast<std::size_t>(watch.shown) + 1].get();
        for (int i = 0; i < tabs->count(); ++i)
            if (Node* box = firstOfType(*tabs->children[static_cast<std::size_t>(i) + 1], "textarea")) box->page_cursor = box->cursorAt();
    }
    cursor_watch_.push_back(std::move(watch));
}

void Ui::tellCursors() {
    for (std::size_t w = 0; w < cursor_watch_.size(); ++w) {
        Node* node = cursor_watch_[w].link->node;
        if (!node) {
            cursor_watch_.erase(cursor_watch_.begin() + static_cast<std::ptrdiff_t>(w--));
            continue;
        }
        std::function<void(int)> function = cursor_watch_[w].function;
        if (!cursor_watch_[w].pages) {
            std::size_t at = node->cursorAt();
            if (at == cursor_watch_[w].last) continue;
            cursor_watch_[w].last = at;
            if (function) function(0);
            continue;
        }
        auto* tabs = static_cast<Tabs*>(node);
        int shown = tabs->count() == 0 ? -1 : tabs->current();
        const Node* page = shown < 0 ? nullptr : tabs->children[static_cast<std::size_t>(shown) + 1].get();
        bool switched = shown != cursor_watch_[w].shown || page != cursor_watch_[w].shown_page;
        cursor_watch_[w].shown = shown;
        cursor_watch_[w].shown_page = page;
        for (int i = 0; i < tabs->count(); ++i) {
            Node* box = firstOfType(*tabs->children[static_cast<std::size_t>(i) + 1], "textarea");
            if (!box) continue;
            bool moved = box->page_cursor != box->cursorAt();
            if (!moved && !(switched && i == shown)) continue;
            box->page_cursor = box->cursorAt();
            if (function) function(i);
            if (w >= cursor_watch_.size() || cursor_watch_[w].link->node != node) break;
        }
    }
}

void Ui::setFocus(const std::string& id) {
    Node* node = lookup(id);
    if (!node) return;
    layout();
    std::vector<Node*> nodes;
    bool bar = title_ && owns(*title_, node);
    collectFocusable(*node, nodes, bar);
    if (nodes.empty() && bar) collectFocusable(*node, nodes, false);
    if (nodes.empty()) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has nothing that takes focus");
        return;
    }
    setFocus(nodes.front());
    revealFocus();
    dirty_ = true;
}

void Ui::bindKey(const std::string& id, std::function<void(const std::string&)> function) {
    Node* node = lookup(id);
    if (!node) return;
    if (node->user_key) {
        *node->user_key = std::move(function);
        return;
    }
    node->user_key = std::make_shared<std::function<void(const std::string&)>>(std::move(function));
    key_watch_.push_back(linkTo(node));
}

bool Ui::tellKey(const Event& e) {
    if (!focused_ || key_watch_.empty()) return false;
    std::string name = keyText(e);
    if (name.empty()) return false;
    std::vector<std::function<void(const std::string&)>> calls;
    for (std::size_t i = 0; i < key_watch_.size(); ++i) {
        Node* node = key_watch_[i]->node;
        if (!node) {
            key_watch_.erase(key_watch_.begin() + static_cast<std::ptrdiff_t>(i--));
            continue;
        }
        if (node->user_key && *node->user_key && owns(*node, focused_)) calls.push_back(*node->user_key);
    }
    Node* before = focused_;
    for (const auto& call : calls) call(name);
    return !calls.empty() && focused_ != before;
}

void detail::UiAccess::dragOutHook(std::function<void(const std::vector<std::string>&)> hook) { drag_out_hook = std::move(hook); }

namespace {

Node* dragOwner(Node& node, const Node* target) {
    if (!owns(node, target)) return nullptr;
    for (const NodePtr& child : node.children)
        if (Node* found = dragOwner(*child, target)) return found;
    return node.on_drag_out && node.isEnabled() ? &node : nullptr;
}

}  // namespace

void Ui::bindDragOut(const std::string& id, std::function<std::vector<std::string>()> function) {
    if (Node* node = lookup(id)) node->on_drag_out = std::move(function);
}

void Ui::dragOut(float x, float y) {
    constexpr float kReach = 4;
    if (std::abs(x - press_x_) < kReach && std::abs(y - press_y_) < kReach) return;
    drag_armed_ = false;
    Node* owner = nullptr;
    for (const NodePtr* tree : {&root_, &title_, &bar_, &status_})
        if (*tree && !owner) owner = dragOwner(**tree, pressed_);
    if (!owner) return;
    std::function<std::vector<std::string>()> function = owner->on_drag_out;
    pressed_->pressed = false;
    pressed_ = nullptr;
    dirty_ = true;
    std::vector<std::string> paths = function();
    if (paths.empty()) return;
    if (drag_out_hook)
        drag_out_hook(paths);
    else
        dragFilesOut(paths);
}

void Ui::bindFiles(const std::string& id, std::function<void(const std::vector<std::string>&)> function) {
    if (id == "window") {
        on_drop_ = std::move(function);
        return;
    }
    if (Node* node = lookup(id)) node->on_drop = std::move(function);
}

void Ui::change(const std::string& id, const std::string& text) {
    Node* node = lookup(id);
    if (!node) return;
    if (!node->values.text) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no text to change");
        return;
    }
    if (*node->values.text == text) return;
    *node->values.text = text;
    dirty_ = true;
}

void Ui::change(const std::string& id, const char* text) { change(id, std::string(text ? text : "")); }

void Ui::change(const std::string& id, bool checked) {
    Node* node = lookup(id);
    if (!node) return;
    if (!node->values.flag) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no checked state to change");
        return;
    }
    if (*node->values.flag == checked) return;
    *node->values.flag = checked;
    dirty_ = true;
}

void Ui::change(const std::string& id, int index) {
    Node* node = lookup(id);
    if (!node) return;
    if (node->values.index) {
        if (*node->values.index == index) return;
        *node->values.index = index;
    } else if (node->values.set_number) {
        double before = node->values.get_number();
        node->values.set_number(index);
        if (node->values.get_number() == before) return;
    } else {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no index or number to change");
        return;
    }
    dirty_ = true;
}

void Ui::change(const std::string& id, double number) {
    Node* node = lookup(id);
    if (!node) return;
    if (!node->values.set_number) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no number to change");
        return;
    }
    double before = node->values.get_number();
    node->values.set_number(number);
    if (node->values.get_number() == before) return;
    dirty_ = true;
}

void Ui::change(const std::string& id, std::vector<std::string> items) {
    Node* node = lookup(id);
    if (!node) return;
    if (!node->values.items) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no items to change");
        return;
    }
    *node->values.items = std::move(items);
    if (auto* list = dynamic_cast<ItemList*>(node)) {
        forgetInside([list](const Node* n) { return n && n != list && owns(*list, n); });
        list->repick();
        list->rebuild();
        bumpTree();
        layout();
    }
    if (auto* group = dynamic_cast<RadioGroup*>(node)) {
        forgetInside([group](const Node* n) { return n && n != group && owns(*group, n); });
        group->build();
        bumpTree();
        layout();
    }
    dirty_ = true;
}

void Ui::change(const std::string& id, std::vector<int> indices) {
    Node* node = lookup(id);
    if (!node) return;
    auto* table = dynamic_cast<Table*>(node);
    if (!table) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no rows to select");
        return;
    }
    table->pickRows(std::move(indices));
    dirty_ = true;
}

void Ui::change(const std::string& id, std::vector<std::vector<Cell>> rows) {
    Node* node = lookup(id);
    if (!node) return;
    if (!node->values.rows) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no rows to change");
        return;
    }
    *node->values.rows = std::move(rows);
    dirty_ = true;
}

void Ui::change(const std::string& id, std::vector<TreeNode> nodes) {
    Node* node = lookup(id);
    if (!node) return;
    if (!node->values.tree) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no tree nodes to change");
        return;
    }
    *node->values.tree = std::move(nodes);
    dirty_ = true;
}

void Ui::change(const std::string& id, std::vector<SidebarItem> items) {
    auto* bar = dynamic_cast<SideBar*>(lookup(id));
    if (!bar) {
        problem("'" + id + "' is not a sidebar");
        return;
    }
    bar->items = std::move(items);
    forgetInside([bar](const Node* n) { return n && n != bar && owns(*bar, n); });
    bar->build();
    bumpTree();
    layout();
    dirty_ = true;
}

void Ui::change(const std::string& id, std::vector<NodePtr> children) {
    Node* node = lookup(id);
    if (!node) return;
    Node* holder = node;
    std::size_t keep = 0;
    if (auto* context = dynamic_cast<ContextMenu*>(node)) holder = context->menu();
    if (dynamic_cast<Tabs*>(node) || dynamic_cast<RadioGroup*>(node) || dynamic_cast<SideBar*>(node) || node->values.text || node->values.flag || node->values.index || node->values.get_number) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no children to change");
        return;
    }
    if (dynamic_cast<TitleBar*>(node) && !node->children.empty() && dynamic_cast<TitleButtons*>(node->children.back().get())) keep = 1;
    forgetInside([holder](const Node* n) { return n && n != holder && owns(*holder, n); });
    std::vector<NodePtr> kept;
    for (std::size_t i = holder->children.size() - keep; i < holder->children.size(); ++i) kept.push_back(std::move(holder->children[i]));
    holder->children.clear();
    for (NodePtr& child : children) addChild(*holder, std::move(child));
    for (NodePtr& child : kept) addChild(*holder, std::move(child));
    bumpTree();
    layout();
    dirty_ = true;
}

std::string Ui::getText(const std::string& id) {
    Node* node = lookup(id);
    if (!node) return {};
    if (node->values.text) return *node->values.text;
    if (auto* list = dynamic_cast<ItemList*>(node)) return list->picked_text;
    if (node->values.items && node->values.index) {
        int i = *node->values.index;
        return i >= 0 && i < static_cast<int>(node->values.items->size()) ? (*node->values.items)[static_cast<std::size_t>(i)] : std::string();
    }
    problem("'" + id + "' (" + std::string(node->type()) + ") has no text");
    return {};
}

bool Ui::getChecked(const std::string& id) {
    Node* node = lookup(id);
    if (!node) return false;
    if (node->values.flag) return *node->values.flag;
    problem("'" + id + "' (" + std::string(node->type()) + ") has no checked state");
    return false;
}

int Ui::getIndex(const std::string& id) {
    Node* node = lookup(id);
    if (!node) return -1;
    if (TabList* list = tabList(node)) return list->entries.empty() ? -1 : list->index;
    if (auto* tabs = dynamic_cast<Tabs*>(node)) return tabs->count() == 0 ? -1 : tabs->current();
    if (node->values.index) return *node->values.index;
    problem("'" + id + "' (" + std::string(node->type()) + ") has no index");
    return -1;
}

std::vector<int> Ui::getIndices(const std::string& id) {
    Node* node = lookup(id);
    if (!node) return {};
    if (auto* table = dynamic_cast<Table*>(node)) return table->picks();
    problem("'" + id + "' (" + std::string(node->type()) + ") has no selected rows");
    return {};
}

std::vector<std::string> Ui::getRow(const std::string& id) {
    Node* node = lookup(id);
    if (!node) return {};
    auto* table = dynamic_cast<Table*>(node);
    if (!table) {
        problem("'" + id + "' (" + std::string(node->type()) + ") has no rows");
        return {};
    }
    int at = table->value();
    if (!table->picked(at) || !node->values.rows) return {};
    std::vector<std::string> row;
    for (const Cell& cell : (*node->values.rows)[static_cast<std::size_t>(at)]) row.push_back(cell.text);
    return row;
}

double Ui::getNumber(const std::string& id) {
    Node* node = lookup(id);
    if (!node) return 0;
    if (node->values.get_number) return node->values.get_number();
    problem("'" + id + "' (" + std::string(node->type()) + ") has no number");
    return 0;
}

void Ui::setEnabled(const std::string& id, bool enabled) {
    Node* node = lookup(id);
    if (!node) return;
    node->fixed_enabled = enabled;
    node->enabled_flag = &node->fixed_enabled;
    node->enabled_when = nullptr;
    dirty_ = true;
}

void Ui::setVisible(const std::string& id, bool visible) {
    Node* node = lookup(id);
    if (!node) return;
    if (auto* box = dynamic_cast<DialogBox*>(node)) {
        box->setOpen(visible);
    } else if (auto* context = dynamic_cast<ContextMenu*>(node)) {
        if (!visible) {
            if (popup_ == context) closePopups();
        } else if (Node* target = context->widget()) {
            openContext(context, target->rect.x, target->rect.y + target->rect.height);
        }
    } else {
        node->visible_when = [visible] { return visible; };
    }
    layout();
    dirty_ = true;
}

void Ui::setTooltip(const std::string& id, const std::string& text) {
    Node* node = lookup(id);
    if (!node) return;
    std::size_t slot = 0;
    Node* parent = nullptr;
    for (const NodePtr* tree : {&root_, &title_, &bar_, &status_})
        if (*tree && !parent) parent = parentOf(**tree, node, slot);
    if (!parent) {
        problem("'" + id + "' cannot take a tooltip");
        return;
    }
    if (auto* tip = dynamic_cast<Tooltip*>(parent); tip && tip->widget() == node) {
        *tip->values.text = text;
    } else {
        parent->children[slot] = wrapTip(std::move(parent->children[slot]), text);
        bumpTree();
    }
    layout();
    dirty_ = true;
}

void Ui::setShortcut(const std::string& id, const std::string& keys) {
    if (Node* node = lookup(id)) {
        node->setShortcut(keys);
        layout();
        dirty_ = true;
    }
}

TextArea Ui::findTextarea(const std::string& id) { return TextArea(linkTo(lookup(id, "textarea"))); }

Input Ui::findInput(const std::string& id) { return Input(linkTo(lookup(id, "input"))); }

Editor Ui::findEditor(const std::string& id) { return Editor(linkTo(lookup(id, "editor"))); }

TabBar Ui::findTabBar(const std::string& id) {
    Node* node = lookup(id);
    if (node && !tabList(node)) {
        problem("'" + id + "' is a " + std::string(node->type()) + ", not a tabbar");
        node = nullptr;
    }
    return TabBar(linkTo(node));
}

Pages Ui::findPages(const std::string& id) { return Pages(this, linkTo(lookup(id, "pages"))); }

void Ui::resolveContexts() {
    std::vector<ContextMenu*> pending;
    for (const NodePtr* tree : {&root_, &title_, &status_})
        if (*tree) collectContexts(**tree, pending);
    for (ContextMenu* context : pending) {
        Node* target = lookup(context->target, nullptr, true);
        if (!target) continue;
        std::size_t own_slot = 0;
        Node* own_parent = nullptr;
        for (const NodePtr* tree : {&root_, &title_, &status_})
            if (*tree && !own_parent) own_parent = parentOf(**tree, context, own_slot);
        if (!own_parent || owns(*context, target)) continue;
        NodePtr held = std::move(own_parent->children[own_slot]);
        own_parent->children.erase(own_parent->children.begin() + static_cast<std::ptrdiff_t>(own_slot));
        std::size_t slot = 0;
        Node* parent = nullptr;
        for (const NodePtr* tree : {&root_, &title_, &status_})
            if (*tree && !parent) parent = parentOf(**tree, target, slot);
        if (!parent) {
            own_parent->children.insert(own_parent->children.begin() + static_cast<std::ptrdiff_t>(own_slot), std::move(held));
            continue;
        }
        context->adopt(std::move(parent->children[slot]));
        parent->children[slot] = std::move(held);
        bumpTree();
    }
}

namespace {

void collectErrors(const Node& node, std::string& out) {
    out += node.shortcutError();
    out += node.fontError();
    for (const NodePtr& child : node.children) collectErrors(*child, out);
}

}  // namespace

std::string Ui::getError() const {
    std::vector<std::string> parts;
    auto keep = [&parts](std::string text) {
        while (!text.empty() && text.back() == '\n') text.pop_back();
        if (!text.empty()) parts.push_back(std::move(text));
    };
    keep(style_error_);
    std::string widgets;
    for (const NodePtr* node : {&root_, &title_, &bar_, &status_})
        if (*node) {
            collectIconErrors(**node, widgets);
            collectErrors(**node, widgets);
        }
    keep(widgets);
    for (const std::string& message : problems_) keep(message);
    std::string out;
    for (const std::string& part : parts) out += (out.empty() ? "" : "\n") + part;
    return out;
}

Component::Component(std::function<NodePtr()> make, std::function<void(Ui&)> behave) : make_(std::move(make)), behave_(std::move(behave)) {}

void Component::attach(Ui& ui) const {
    if (make_) ui.attach(make_());
    if (behave_) behave_(ui);
}

bool Ui::openNew() {
    if (!app_) return false;
    Ui& other = app_->open(open_title_, open_width_, open_height_, open_options_, open_build_);
    return !other.closed();
}

App& Ui::app() const {
    if (!app_) throw std::logic_error("cx::gui: Ui::app() needs a window opened with App::open()");
    return *app_;
}

}  // namespace cx::gui
