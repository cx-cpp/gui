#include <algorithm>
#include <utility>

#include "cx/gui/ui.hpp"
#include "style.hpp"
#include "utf8.hpp"

namespace cx::gui {

namespace {

constexpr float kInputWidth = 200;
constexpr float kInputPadX = 8;
constexpr std::size_t kMaxUndo = 200;

std::size_t nextPos(const std::string& s, std::size_t i) {
    if (i < s.size()) nextCodepoint(s, i);
    return i;
}

std::size_t prevPos(const std::string& s, std::size_t pos) {
    std::size_t last = 0;
    for (std::size_t i = 0; i < pos && i < s.size();) {
        last = i;
        nextCodepoint(s, i);
    }
    return last;
}

std::size_t snap(const std::string& s, std::size_t pos) {
    if (pos >= s.size()) return s.size();
    std::size_t i = 0;
    while (nextPos(s, i) <= pos) i = nextPos(s, i);
    return i;
}

int charClass(const std::string& s, std::size_t i) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c == ' ') return 0;
    bool word = c >= 0x80 || c == '_' || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    return word ? 1 : 2;
}

std::size_t wordLeft(const std::string& s, std::size_t pos) {
    while (pos > 0 && charClass(s, prevPos(s, pos)) == 0) pos = prevPos(s, pos);
    if (pos == 0) return 0;
    int kind = charClass(s, prevPos(s, pos));
    while (pos > 0 && charClass(s, prevPos(s, pos)) == kind) pos = prevPos(s, pos);
    return pos;
}

std::size_t wordRight(const std::string& s, std::size_t pos) {
    if (pos < s.size()) {
        int kind = charClass(s, pos);
        while (pos < s.size() && charClass(s, pos) == kind) pos = nextPos(s, pos);
    }
    while (pos < s.size() && charClass(s, pos) == 0) pos = nextPos(s, pos);
    return pos;
}

std::string singleLine(const std::string& text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') continue;
        if (c == '\n' || c == '\r' || c == '\t')
            out += ' ';
        else if (c >= 0x20 && c != 0x7F)
            out += text[i];
    }
    return out;
}

bool isHangul(const std::string& text) {
    for (std::size_t i = 0; i < text.size();) {
        std::uint32_t c = nextCodepoint(text, i);
        if (!((c >= 0x1100 && c <= 0x11FF) || (c >= 0x3130 && c <= 0x318F) || (c >= 0xAC00 && c <= 0xD7A3))) return false;
    }
    return !text.empty();
}

class Input : public Node {
public:
    Input(std::string hint, std::string& value, std::function<void()> on_enter) : hint_(std::move(hint)), value_(value), known_(value), on_enter_(std::move(on_enter)) {
        view_.cursor = view_.anchor = value.size();
        shown_ = view_;
        shown_value_ = value;
    }

    void measure(const TextStyle& style) override {
        refresh();
        style_ = style;
        rect.width = hasFont(style) ? kInputWidth : kWidgetWidth;
        rect.height = hasFont(style) ? textHeight(style) + padding().top + padding().bottom : kWidgetHeight;
    }

    const char* type() const override { return "input"; }

    Cursor defaultCursor() const override { return Cursor::Text; }

    std::optional<Color> background(const TextStyle&) const override { return look.background.value_or(kPanel); }

    Edges defaultBorder() const override { return Edges{1, 1, 1, 1}; }

    Color defaultBorderColor(const TextStyle&) const override { return focused ? kAccent : hovered && !disabled ? kDim : kBorder; }

    Edges defaultPadding() const override { return Edges{kTextPadY, kInputPadX, kTextPadY, kInputPadX}; }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        float inner = innerWidth();
        float caret = caretOffset();
        if (caret < scroll_) scroll_ = caret;
        if (caret + kCaretWidth > scroll_ + inner) scroll_ = caret + kCaretWidth - inner;
        scroll_ = std::clamp(scroll_, 0.f, std::max(0.f, textWidth(style_, display()) + kCaretWidth - inner));
        float spare = inner - textWidth(style_, display()) - kCaretWidth;
        if (spare > 0) scroll_ = -spare * align();
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        if (!hasFont(style)) return;

        std::string text = display();
        Color ink = textColor(style, disabled);
        float left = rect.x + padding().left;
        float x = left - scroll_;
        float y = textY();
        float height = textHeight(style);
        list.pushClip(left, rect.y + 1, innerWidth(), rect.height - 2);
        if (focused && low() != high()) {
            float from = textWidth(style, value_.substr(0, low()));
            float to = textWidth(style, value_.substr(0, high()));
            list.rect(x + from, y - 2, to - from, height + 4, kSelection);
        }
        if (!text.empty())
            drawText(list, style, x, y, text, ink);
        else if (!hint_.empty())
            drawText(list, style, left + std::max(0.f, innerWidth() - textWidth(style, hint_)) * align(), y, hint_, style.color ? fade(*style.color, 0.45f) : kDisabled);
        if (!view_.compose.empty()) {
            float from = textWidth(style, value_.substr(0, view_.cursor));
            list.rect(x + from, y + height, caretOffset() - from, 1, ink);
        }
        if (focused) {
            Rect c = caret();
            list.rect(c.x, c.y, c.width, c.height, ink);
        }
        list.popClip();
    }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }
    bool takesText() const override { return true; }

    bool changed() const override { return value_ != shown_value_ || !(view_ == shown_); }

    void synced() override {
        shown_ = view_;
        shown_value_ = value_;
    }

    Rect caret() const override {
        return Rect{rect.x + padding().left - scroll_ + caretOffset(), textY() - 1, kCaretWidth, textHeight(style_) + 2};
    }

    void press(float x, float, int clicks, bool shift) override {
        refresh();
        std::size_t pos = indexAt(x);
        last_edit_ = Edit::None;
        drag_from_ = drag_to_ = pos;
        by_word_ = clicks == 2;
        if (clicks >= 3) {
            drag_from_ = 0;
            drag_to_ = value_.size();
            select(0, value_.size());
        } else if (clicks == 2) {
            if (pos > 0 && (pos == value_.size() || xOf(pos) > x)) pos = prevPos(value_, pos);
            drag_from_ = wordStart(pos);
            drag_to_ = wordEnd(pos);
            select(drag_from_, drag_to_);
        } else if (shift) {
            view_.cursor = pos;
            drag_from_ = drag_to_ = view_.anchor;
        } else {
            select(pos, pos);
        }
    }

    void drag(float x, float) override {
        refresh();
        std::size_t pos = indexAt(x);
        if (by_word_ && pos > drag_to_) pos = wordEnd(prevPos(value_, pos));
        if (by_word_ && pos < drag_from_) pos = wordStart(pos);
        if (pos < drag_from_)
            select(drag_to_, pos);
        else
            select(drag_from_, std::max(pos, drag_to_));
    }

    void selectAll() override {
        refresh();
        last_edit_ = Edit::None;
        select(0, value_.size());
    }

    void insertText(const std::string& text) override {
        refresh();
        view_.compose.clear();
        std::string line = singleLine(text);
        if (!line.empty()) replace(line, Edit::Type);
        if (std::exchange(enter_waits_, false)) on_enter_();
    }

    void compose(const std::string& text) override {
        refresh();
        if (!text.empty() && low() != high()) replace("", Edit::Other);
        view_.compose = text;
        if (!text.empty()) enter_waits_ = false;
    }

    bool commit() override {
        enter_waits_ = false;
        if (view_.compose.empty()) return false;
        insertText(std::string(view_.compose));
        return true;
    }

    bool key(const Event& e, Window& window) override {
        refresh();
        enter_waits_ = false;
        if (!view_.compose.empty()) {
            enter_waits_ = on_enter_ && e.key == Key::Enter && !e.repeat && !e.ctrl && !e.alt && isHangul(view_.compose);
            return true;
        }
        if (e.alt) return false;
        if (e.ctrl) return command(e, window);
        switch (e.key) {
            case Key::Enter:
                if (!on_enter_) return false;
                if (!e.repeat) on_enter_();
                return true;
            case Key::Left: move(low() != high() && !e.shift ? low() : prevPos(value_, view_.cursor), e.shift); return true;
            case Key::Right: move(low() != high() && !e.shift ? high() : nextPos(value_, view_.cursor), e.shift); return true;
            case Key::Home: move(0, e.shift); return true;
            case Key::End: move(value_.size(), e.shift); return true;
            case Key::Backspace: erase(prevPos(value_, view_.cursor)); return true;
            case Key::Delete: erase(nextPos(value_, view_.cursor)); return true;
            case Key::Space:
            case Key::Minus:
            case Key::Equal:
            case Key::Comma:
            case Key::Period:
            case Key::Slash: return true;
            default: return (e.key >= Key::A && e.key <= Key::Z) || (e.key >= Key::Num0 && e.key <= Key::Num9);
        }
    }

private:
    enum class Edit { None, Type, Erase, Other };

    struct View {
        std::size_t cursor = 0;
        std::size_t anchor = 0;
        std::string compose;
        bool operator==(const View&) const = default;
    };

    struct State {
        std::string value;
        std::size_t cursor = 0;
        std::size_t anchor = 0;
    };

    static constexpr float kCaretWidth = 1;

    float align() const { return alignFactor(look.align.value_or(TextAlign::Left)); }

    float innerWidth() const { return std::max(0.f, rect.width - padding().left - padding().right); }

    float textY() const {
        Edges pad = padding();
        return rect.y + pad.top + (rect.height - pad.top - pad.bottom - textHeight(style_)) / 2;
    }

    bool command(const Event& e, Window& window) {
        switch (e.key) {
            case Key::A: selectAll(); return true;
            case Key::C:
            case Key::X:
                if (low() != high()) {
                    window.setClipboard(value_.substr(low(), high() - low()));
                    if (e.key == Key::X) replace("", Edit::Other);
                }
                return true;
            case Key::V: {
                std::string text = singleLine(window.clipboard());
                if (!text.empty()) replace(text, Edit::Other);
                return true;
            }
            case Key::Z: e.shift ? restore(redo_, undo_) : restore(undo_, redo_); return true;
            case Key::Y: restore(redo_, undo_); return true;
            case Key::Left: move(wordLeft(value_, view_.cursor), e.shift); return true;
            case Key::Right: move(wordRight(value_, view_.cursor), e.shift); return true;
            case Key::Home: move(0, e.shift); return true;
            case Key::End: move(value_.size(), e.shift); return true;
            case Key::Backspace: erase(wordLeft(value_, view_.cursor)); return true;
            case Key::Delete: erase(wordRight(value_, view_.cursor)); return true;
            default: return false;
        }
    }

    void refresh() {
        if (value_ == known_) return;
        bool at_end = view_.cursor == known_.size();
        known_ = value_;
        undo_.clear();
        redo_.clear();
        last_edit_ = Edit::None;
        view_.cursor = at_end ? value_.size() : snap(value_, view_.cursor);
        view_.anchor = view_.cursor;
        drag_from_ = drag_to_ = view_.cursor;
    }

    void select(std::size_t anchor, std::size_t cursor) {
        view_.anchor = anchor;
        view_.cursor = cursor;
    }

    void move(std::size_t pos, bool keep_anchor) {
        last_edit_ = Edit::None;
        view_.cursor = pos;
        if (!keep_anchor) view_.anchor = pos;
    }

    void erase(std::size_t to) {
        if (low() == high()) {
            if (to == view_.cursor) return;
            std::size_t from = view_.cursor;
            save(Edit::Erase);
            select(from, to);
            cut("");
        } else {
            replace("", Edit::Other);
        }
    }

    void replace(const std::string& text, Edit kind) {
        bool new_word = low() > 0 && value_[low() - 1] == ' ' && text != " ";
        if (low() != high() || (kind == Edit::Type && new_word)) last_edit_ = Edit::None;
        save(kind);
        cut(text);
    }

    void cut(const std::string& text) {
        std::size_t at = low();
        value_.replace(at, high() - at, text);
        known_ = value_;
        select(at + text.size(), at + text.size());
    }

    void save(Edit kind) {
        redo_.clear();
        if (kind == Edit::Other || kind != last_edit_) {
            undo_.push_back({value_, view_.cursor, view_.anchor});
            if (undo_.size() > kMaxUndo) undo_.erase(undo_.begin());
        }
        last_edit_ = kind;
    }

    void restore(std::vector<State>& from, std::vector<State>& to) {
        if (from.empty()) return;
        to.push_back({value_, view_.cursor, view_.anchor});
        State s = std::move(from.back());
        from.pop_back();
        value_ = known_ = s.value;
        select(s.anchor, s.cursor);
        last_edit_ = Edit::None;
    }

    std::size_t low() const { return std::min({view_.cursor, view_.anchor, value_.size()}); }

    std::size_t high() const { return std::min(std::max(view_.cursor, view_.anchor), value_.size()); }

    std::size_t wordStart(std::size_t pos) const {
        if (value_.empty()) return 0;
        if (pos >= value_.size()) pos = prevPos(value_, value_.size());
        int kind = charClass(value_, pos);
        while (pos > 0 && charClass(value_, prevPos(value_, pos)) == kind) pos = prevPos(value_, pos);
        return pos;
    }

    std::size_t wordEnd(std::size_t pos) const {
        if (pos >= value_.size()) return value_.size();
        int kind = charClass(value_, pos);
        while (pos < value_.size() && charClass(value_, pos) == kind) pos = nextPos(value_, pos);
        return pos;
    }

    std::string display() const {
        std::size_t at = std::min(view_.cursor, value_.size());
        return value_.substr(0, at) + view_.compose + value_.substr(at);
    }

    float caretOffset() const { return textWidth(style_, value_.substr(0, view_.cursor) + view_.compose); }

    float xOf(std::size_t pos) const { return rect.x + padding().left - scroll_ + textWidth(style_, value_.substr(0, pos)); }

    std::size_t indexAt(float x) const {
        if (!hasFont(style_)) return value_.size();
        float left = xOf(0);
        for (std::size_t i = 0; i < value_.size();) {
            std::size_t next = nextPos(value_, i);
            float right = left + textWidth(style_, value_.substr(i, next - i));
            if (x < (left + right) / 2) return i;
            left = right;
            i = next;
        }
        return value_.size();
    }

    std::string hint_;
    std::string& value_;
    std::string known_;
    std::string shown_value_;
    View view_;
    View shown_;
    TextStyle style_;
    std::function<void()> on_enter_;
    bool enter_waits_ = false;
    float scroll_ = 0;
    std::size_t drag_from_ = 0;
    std::size_t drag_to_ = 0;
    bool by_word_ = false;
    Edit last_edit_ = Edit::None;
    std::vector<State> undo_;
    std::vector<State> redo_;
};

}  // namespace

NodePtr input(std::string hint, std::string& value, std::function<void()> on_enter) { return std::make_unique<Input>(std::move(hint), value, std::move(on_enter)); }

}  // namespace cx::gui
