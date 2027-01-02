#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

#include "cx/gui/font.hpp"
#include "cx/gui/ui.hpp"
#include "file.hpp"
#include "part.hpp"
#include "style.hpp"
#include "utf8.hpp"

namespace cx::gui {

namespace detail {

enum class TextEdit { None, Type, Erase, Other };

struct TextState {
    std::string value;
    std::size_t cursor = 0;
    std::size_t anchor = 0;
    std::uint64_t at = 0;
};

struct TextHistory {
    std::vector<TextState> undo;
    std::vector<TextState> redo;
    TextEdit last = TextEdit::None;
    const void* owner = nullptr;
    std::uint64_t at = 0;
    std::uint64_t next_at = 0;
    std::uint64_t saved_at = 0;
    std::string saved;
    bool forced_modified = false;
};

struct DocState {
    std::string text;
    TextHistory history;
    int version = 0;
    std::function<void()> on_change;
    std::vector<std::size_t> starts{0};
    int starts_version = 0;

    static std::shared_ptr<DocState> of(Document& doc) { return doc.state_; }

    std::vector<std::vector<ColorRange>> colors;
    std::string colors_base;
    int colors_version = 0;
    std::vector<std::string> color_names;

    void changed() {
        ++version;
        if (!colors.empty()) moveColors();
        if (on_change) on_change();
    }

    void moveColors() {
        const std::string& was = colors_base;
        std::size_t keep = std::min(was.size(), text.size());
        std::size_t head = static_cast<std::size_t>(std::mismatch(was.begin(), was.begin() + static_cast<std::ptrdiff_t>(keep), text.begin()).first - was.begin());
        std::size_t tail = static_cast<std::size_t>(std::mismatch(was.rbegin(), was.rbegin() + static_cast<std::ptrdiff_t>(keep - head), text.rbegin()).first - was.rbegin());
        std::size_t first = static_cast<std::size_t>(std::count(was.begin(), was.begin() + static_cast<std::ptrdiff_t>(head), '\n'));
        std::vector<std::vector<ColorRange>> moved(lineStarts().size());
        std::size_t delta = moved.size() - colors.size();
        for (std::size_t k = 0; k < first && k < colors.size() && k < moved.size(); ++k) moved[k] = std::move(colors[k]);
        std::size_t cut = was.size() - tail;
        std::size_t new_cut = text.size() - tail;
        auto keep_line = [&](std::size_t line, std::size_t start) {
            std::size_t at = new_cut + (start - cut);
            if (line >= first && line < colors.size() && line + delta < moved.size() && (start > cut || at == 0 || text[at - 1] == '\n')) moved[line + delta] = std::move(colors[line]);
        };
        std::size_t line = colors.size();
        for (std::size_t i = was.size(); i-- > 0 && i + 1 >= cut;)
            if (was[i] == '\n') keep_line(--line, i + 1);
        if (cut == 0) keep_line(0, 0);
        colors = std::move(moved);
        colors_base = text;
        ++colors_version;
    }

    void setColors(int line, std::vector<ColorRange> ranges) {
        if (line < 0 || static_cast<std::size_t>(line) >= lineStarts().size()) return;
        if (colors.empty()) {
            colors.resize(lineStarts().size());
            colors_base = text;
        }
        for (const ColorRange& range : ranges)
            if (std::find(color_names.begin(), color_names.end(), range.name) == color_names.end()) color_names.push_back(range.name);
        std::stable_sort(ranges.begin(), ranges.end(), [](const ColorRange& a, const ColorRange& b) { return a.start < b.start; });
        colors[static_cast<std::size_t>(line)] = std::move(ranges);
        ++colors_version;
    }

    const std::vector<std::size_t>& lineStarts() {
        if (starts_version == version) return starts;
        starts.assign(1, 0);
        for (std::size_t i = text.find('\n'); i != std::string::npos; i = text.find('\n', i + 1)) starts.push_back(i + 1);
        starts_version = version;
        return starts;
    }
};

}  // namespace detail

using namespace detail;

namespace {

constexpr float kInputWidth = 200;
constexpr float kAreaWidth = 300;
constexpr float kSpinWidth = 120;
constexpr float kInputPadX = 8;
constexpr float kCaretWidth = 1;
constexpr float kSlack = 0.01f;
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
    if (c == '\n') return 3;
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

std::string multiLine(const std::string& text, int tab = 4) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') continue;
        if (c == '\n' || c == '\r')
            out += '\n';
        else if (c == '\t')
            out.append(static_cast<std::size_t>(tab), ' ');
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

class TextBox : public Node {
public:
    TextBox(std::string hint, std::string& value, std::function<void()> on_change, DocState* doc = nullptr)
        : hint_(std::move(hint)), value_(value), known_(value), on_change_(std::move(on_change)), doc_(doc) {
        parts = {&caret_, &select_};
        if (doc_) hist_ = &doc_->history;
        if (!doc_) hist_->saved = value;
        view_.cursor = view_.anchor = value.size();
        shown_ = view_;
        shown_value_ = value;
    }

    Cursor defaultCursor() const override { return Cursor::Text; }

    std::optional<Color> background(const TextStyle&) const override { return look.background.value_or(kPanel); }

    Edges defaultBorder() const override { return Edges{1, 1, 1, 1}; }

    Color defaultBorderColor(const TextStyle&) const override { return focused ? kAccent : hovered && !disabled ? kDim : kBorder; }

    Edges defaultPadding() const override { return Edges{kTextPadY, kInputPadX, kTextPadY, kInputPadX}; }

    bool clickable() const override { return true; }

    bool focusable() const override { return true; }

    bool takesText() const override { return true; }

    bool hasHint() const override { return true; }

    bool changed() const override { return value_ != shown_value_ || !(view_ == shown_) || font_version_ != shown_font_version_; }

    std::size_t cursorAt() const override { return view_.cursor; }

    void synced() override {
        shown_ = view_;
        shown_value_ = value_;
        shown_font_version_ = font_version_;
    }

    void setFontFamily(const std::string& family) override {
        if (family.empty()) {
            font_face_.reset();
            font_family_.clear();
            font_problem_.clear();
            ++font_version_;
            return;
        }
        if (family == fontFamily()) return;
        std::shared_ptr<const Font> face = familyFont(family);
        if (!face) {
            font_problem_ = "unknown font '" + family + "'\n";
            return;
        }
        font_face_ = std::move(face);
        font_family_ = family;
        font_problem_.clear();
        ++font_version_;
    }

    std::string fontFamily() const override { return font_face_ ? font_family_ : defaultFamily(); }

    void setFontPixels(int size) override {
        font_size_ = size > 0 ? std::min(size, 1024) : 0;
        ++font_version_;
    }

    int fontPixels() const override { return font_size_ > 0 ? font_size_ : css_size_; }

    std::string fontError() const override { return font_problem_; }

    void press(float x, float y, int clicks, bool shift) override {
        refresh();
        std::size_t pos = indexAt(x, y);
        hist_->last = Edit::None;
        drag_from_ = drag_to_ = pos;
        by_word_ = clicks == 2;
        if (clicks >= 3) {
            auto [from, to] = lineRange(pos);
            drag_from_ = from;
            drag_to_ = to;
            select(from, to);
        } else if (clicks == 2) {
            pos = charAt(x, y);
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

    void drag(float x, float y) override {
        refresh();
        std::size_t pos = indexAt(x, y);
        if (by_word_ && pos > drag_to_) pos = wordEnd(prevPos(value_, pos));
        if (by_word_ && pos < drag_from_) pos = wordStart(pos);
        if (pos < drag_from_)
            select(drag_to_, pos);
        else
            select(drag_from_, std::max(pos, drag_to_));
    }

    void selectAll() override {
        refresh();
        hist_->last = Edit::None;
        select(0, value_.size());
    }

    void compose(const std::string& text) override {
        refresh();
        if (!text.empty() && low() != high()) replace("", Edit::Other);
        view_.compose = text;
        if (!text.empty()) enter_waits_ = false;
        notify();
    }

    bool commit() override {
        enter_waits_ = false;
        if (view_.compose.empty()) return false;
        insertText(std::string(view_.compose));
        return true;
    }

protected:
    using Edit = TextEdit;

    struct View {
        std::size_t cursor = 0;
        std::size_t anchor = 0;
        std::string compose;
        bool operator==(const View&) const = default;
    };

    using State = TextState;

    virtual std::size_t indexAt(float x, float y) = 0;
    virtual std::size_t charAt(float x, float y) = 0;
    virtual std::pair<std::size_t, std::size_t> lineRange(std::size_t) const { return {0, value_.size()}; }
    virtual std::string clean(const std::string& text) const = 0;

    float align() const { return alignFactor(look.align.value_or(TextAlign::Left)); }

    void prepareParts(const TextStyle& style) {
        caret_.prepare(style);
        select_.prepare(style);
    }

    float caretWidth() const { return caret_.layout.width.unit == Length::Unit::Auto ? kCaretWidth : caret_.outerWidth(0); }

    void drawCaret(DrawList& list, const TextStyle& style, const Rect& c) const {
        if (!caret_.shown()) return;
        TextStyle own = caret_.styled(style);
        Color color = caret_.look.background ? *caret_.look.background : textColor(own, disabled);
        list.box(c.x, c.y, c.width, c.height, color, caret_.shapeOf(c));
    }

    void drawSelection(DrawList& list, float x, float y, float width, float height) const {
        if (width > 0) list.box(x, y, width, height, select_.look.background.value_or(kSelection), select_.shapeOf(Rect{x, y, width, height}));
    }

    Part caret_{"caret"};
    Part select_{"selection"};

    virtual float reserved() const { return 0; }

    float innerWidth() const { return std::max(0.f, rect.width - padding().left - padding().right - reserved()); }

    float innerHeight() const { return std::max(0.f, rect.height - padding().top - padding().bottom); }

    Color hintColor(const TextStyle& style) const {
        if (look.hint) return *look.hint;
        return style.color ? fade(*style.color, 0.45f) : kDisabled;
    }

    bool editKey(const Event& e) {
        if (e.ctrl) return command(e.key, e.shift);
        switch (e.key) {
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

    bool editCommand(Key key) override {
        refresh();
        bool used = false;
        if (key == Key::Delete) {
            used = low() != high();
            if (used) replace("", Edit::Other);
        } else {
            used = command(key, false);
        }
        notify();
        return used;
    }

    bool matchesAt(std::size_t pos, const std::string& text, bool match_case) const {
        auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
        if ((static_cast<unsigned char>(value_[pos]) & 0xC0) == 0x80) return false;
        for (std::size_t i = 0; i < text.size(); ++i)
            if (match_case ? value_[pos + i] != text[i] : lower(value_[pos + i]) != lower(text[i])) return false;
        return true;
    }

    std::string selection() const override {
        if (value_ != known_) return {};
        return value_.substr(low(), high() - low());
    }

    void replaceText(const std::string& text) override {
        refresh();
        std::string clean_text = clean(text);
        if (clean_text.empty() && low() == high()) return;
        replace(clean_text, Edit::Other);
        notify();
    }

    int replaceAllText(const std::string& find, const std::string& with, const FindOptions& options) override {
        refresh();
        std::size_t n = find.size();
        if (n == 0 || n > value_.size()) return 0;
        std::string replacement = clean(with);
        std::string out;
        int count = 0;
        std::size_t pos = 0;
        while (pos < value_.size()) {
            if (pos + n <= value_.size() && matchesAt(pos, find, options.matchCase)) {
                out += replacement;
                pos += n;
                ++count;
            } else {
                out += value_[pos++];
            }
        }
        if (count == 0) return 0;
        hist_->last = Edit::None;
        save(Edit::Other);
        value_ = known_ = out;
        hist_->at = ++hist_->next_at;
        ++edits_;
        edited_ = true;
        std::size_t at = snap(value_, std::min(view_.cursor, value_.size()));
        select(at, at);
        notify();
        return count;
    }

    bool findText(const std::string& text, const FindOptions& options) override {
        refresh();
        std::size_t n = text.size();
        if (n == 0 || n > value_.size()) return false;
        auto matches = [&](std::size_t pos) { return matchesAt(pos, text, options.matchCase); };
        std::size_t last = value_.size() - n;
        std::size_t found = std::string::npos;
        if (options.backward) {
            for (std::size_t pos = std::min(last + 1, low() >= n ? low() - n + 1 : 0); pos-- > 0;)
                if (matches(pos)) {
                    found = pos;
                    break;
                }
            if (found == std::string::npos && options.wrap)
                for (std::size_t pos = last + 1; pos-- > 0;)
                    if (matches(pos)) {
                        found = pos;
                        break;
                    }
        } else {
            for (std::size_t pos = high(); pos <= last; ++pos)
                if (matches(pos)) {
                    found = pos;
                    break;
                }
            if (found == std::string::npos && options.wrap)
                for (std::size_t pos = 0; pos <= last; ++pos)
                    if (matches(pos)) {
                        found = pos;
                        break;
                    }
        }
        if (found == std::string::npos) return false;
        hist_->last = Edit::None;
        select(found, found + n);
        return true;
    }

    unsigned editState() const override {
        if (value_ != known_) return 0;
        bool modified = hist_->forced_modified || value_.size() != hist_->saved.size() || value_ != hist_->saved;
        return (low() != high() ? 1u : 0u) | (hist_->undo.empty() ? 0u : 2u) | (hist_->redo.empty() ? 0u : 4u) | (modified ? 8u : 0u);
    }

    void markSaved() override {
        refresh();
        hist_->saved_at = hist_->at;
        hist_->saved = value_;
    }

    bool unsaved() const override { return hist_->at != hist_->saved_at && (value_.size() != hist_->saved.size() || value_ != hist_->saved); }

    void setModified(bool modified) override {
        refresh();
        hist_->forced_modified = modified;
        if (!modified) hist_->saved = value_;
    }

    bool command(Key key, bool shift) {
        switch (key) {
            case Key::A: selectAll(); return true;
            case Key::C:
            case Key::X:
                if (low() != high()) {
                    writeClipboard(value_.substr(low(), high() - low()));
                    if (key == Key::X) replace("", Edit::Other);
                }
                return true;
            case Key::V: {
                std::string text = clean(readClipboard());
                if (!text.empty()) replace(text, Edit::Other);
                return true;
            }
            case Key::Z: shift ? restore(hist_->redo, hist_->undo) : restore(hist_->undo, hist_->redo); return true;
            case Key::Y: restore(hist_->redo, hist_->undo); return true;
            case Key::Left: move(wordLeft(value_, view_.cursor), shift); return true;
            case Key::Right: move(wordRight(value_, view_.cursor), shift); return true;
            case Key::Home: move(0, shift); return true;
            case Key::End: move(value_.size(), shift); return true;
            case Key::Backspace: erase(wordLeft(value_, view_.cursor)); return true;
            case Key::Delete: erase(wordRight(value_, view_.cursor)); return true;
            default: return false;
        }
    }

    void refresh() {
        if (value_ == known_) return;
        if (doc_) {
            follow();
            return;
        }
        bool at_end = view_.cursor == known_.size();
        known_ = value_;
        hist_->saved = value_;
        hist_->forced_modified = false;
        hist_->at = hist_->saved_at = ++hist_->next_at;
        ++edits_;
        hist_->undo.clear();
        hist_->redo.clear();
        hist_->last = Edit::None;
        view_.cursor = at_end ? value_.size() : snap(value_, view_.cursor);
        view_.anchor = view_.cursor;
        drag_from_ = drag_to_ = view_.cursor;
    }

    void follow() {
        std::size_t was = known_.size();
        std::size_t now = value_.size();
        std::size_t keep = std::min(was, now);
        std::size_t head = static_cast<std::size_t>(std::mismatch(known_.begin(), known_.begin() + static_cast<std::ptrdiff_t>(keep), value_.begin()).first - known_.begin());
        std::size_t tail = static_cast<std::size_t>(std::mismatch(known_.rbegin(), known_.rbegin() + static_cast<std::ptrdiff_t>(keep - head), value_.rbegin()).first - known_.rbegin());
        auto shift = [&](std::size_t pos) {
            if (pos <= head) return snap(value_, pos);
            if (pos >= was - tail) return snap(value_, pos - was + now);
            return snap(value_, now - tail);
        };
        view_.cursor = shift(view_.cursor);
        view_.anchor = shift(view_.anchor);
        drag_from_ = shift(drag_from_);
        drag_to_ = shift(drag_to_);
        known_ = value_;
        ++edits_;
        followed_ = true;
        followed_view_ = view_;
        followed_edits_ = edits_;
    }

    void notify() {
        if (!std::exchange(edited_, false)) return;
        if (doc_) doc_->changed();
        if (on_change_) on_change_();
    }

    void select(std::size_t anchor, std::size_t cursor) {
        view_.anchor = anchor;
        view_.cursor = cursor;
    }

    void move(std::size_t pos, bool keep_anchor) {
        hist_->last = Edit::None;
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
        bool new_word = low() > 0 && (value_[low() - 1] == ' ' || value_[low() - 1] == '\n') && text != " ";
        if (low() != high() || (kind == Edit::Type && new_word)) hist_->last = Edit::None;
        save(kind);
        cut(text);
    }

    void cut(const std::string& text) {
        std::size_t at = low();
        value_.replace(at, high() - at, text);
        known_ = value_;
        hist_->at = ++hist_->next_at;
        ++edits_;
        edited_ = true;
        select(at + text.size(), at + text.size());
    }

    void save(Edit kind) {
        hist_->redo.clear();
        if (kind == Edit::Other || kind != hist_->last || hist_->owner != this) {
            hist_->undo.push_back({value_, view_.cursor, view_.anchor, hist_->at});
            if (hist_->undo.size() > kMaxUndo) hist_->undo.erase(hist_->undo.begin());
        }
        hist_->last = kind;
        hist_->owner = this;
    }

    void restore(std::vector<State>& from, std::vector<State>& to) {
        if (from.empty()) return;
        to.push_back({value_, view_.cursor, view_.anchor, hist_->at});
        State s = std::move(from.back());
        from.pop_back();
        value_ = known_ = s.value;
        hist_->at = s.at;
        ++edits_;
        edited_ = true;
        select(s.anchor, s.cursor);
        hist_->last = Edit::None;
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

    std::string hint_;
    std::string& value_;
    std::string known_;
    std::string shown_value_;
    View view_;
    View shown_;
    TextStyle own(const TextStyle& style) const {
        TextStyle out = style;
        if (font_face_) {
            out.font = font_face_.get();
            out.bold_font = nullptr;
        }
        if (font_size_ > 0) out.size = font_size_;
        return out;
    }

    TextStyle style_;
    int css_size_ = 16;
    std::shared_ptr<const Font> font_face_;
    std::string font_family_;
    std::string font_problem_;
    int font_size_ = 0;
    int font_version_ = 0;
    int shown_font_version_ = 0;
    std::function<void()> on_change_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    bool enter_waits_ = false;
    bool edited_ = false;
    std::size_t edits_ = 0;
    std::size_t drag_from_ = 0;
    std::size_t drag_to_ = 0;
    bool by_word_ = false;
    DocState* doc_ = nullptr;
    TextHistory own_history_;
    TextHistory* hist_ = &own_history_;
    bool followed_ = false;
    View followed_view_;
    std::size_t followed_edits_ = 0;
};

class InputBox : public TextBox {
public:
    InputBox(std::string hint, std::string& value, std::function<void()> on_enter) : TextBox(std::move(hint), value, nullptr), on_enter_(std::move(on_enter)) {}

    void measure(const TextStyle& base) override {
        refresh();
        css_size_ = base.size;
        style_ = own(base);
        const TextStyle& style = style_;
        prepareParts(base);
        rect.width = hasFont(style) ? kInputWidth : kWidgetWidth;
        rect.height = hasFont(style) ? textHeight(style) + padding().top + padding().bottom : kWidgetHeight;
    }

    const char* type() const override { return "input"; }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        float inner = innerWidth();
        float caret = caretOffset();
        if (caret < scroll_) scroll_ = caret;
        if (caret + caretWidth() > scroll_ + inner) scroll_ = caret + caretWidth() - inner;
        scroll_ = std::clamp(scroll_, 0.f, std::max(0.f, textWidth(style_, display()) + caretWidth() - inner));
        float spare = inner - textWidth(style_, display()) - caretWidth();
        if (spare > 0) scroll_ = -spare * align();
    }

    void paint(DrawList& list, const TextStyle& base) const override {
        TextStyle style = own(base);
        if (!hasFont(style)) return;

        std::string text = display();
        Color ink = textColor(style, disabled);
        float left = rect.x + padding().left;
        float x = left - scroll_;
        float y = textY();
        float height = textHeight(style);
        list.pushClip(left, rect.y + 1, innerWidth(), rect.height - 2);
        float from = textWidth(style, value_.substr(0, low()));
        float to = textWidth(style, value_.substr(0, high()));
        bool selected = low() != high();
        if (selected) drawSelection(list, x + from, y - 2, to - from, height + 4);
        if (selected && select_.look.color && !text.empty()) {
            drawText(list, style, x, y, text, ink);
            list.pushClip(x + from, y - 2, to - from, height + 4);
            drawText(list, style, x, y, text, textColor(select_.styled(style), disabled));
            list.popClip();
        } else if (!text.empty())
            drawText(list, style, x, y, text, ink);
        else if (!hint_.empty())
            drawText(list, style, left + std::max(0.f, innerWidth() - textWidth(style, hint_)) * align(), y, hint_, hintColor(style));
        if (!view_.compose.empty()) {
            float from = textWidth(style, value_.substr(0, view_.cursor));
            list.rect(x + from, y + height, caretOffset() - from, 1, ink);
        }
        if (focused) drawCaret(list, style, caret());
        list.popClip();
    }

    Rect caret() const override {
        return Rect{rect.x + padding().left - scroll_ + caretOffset(), textY() - 1, caretWidth(), textHeight(style_) + 2};
    }

    void insertText(const std::string& text) override {
        refresh();
        view_.compose.clear();
        std::string line = singleLine(text);
        if (!line.empty()) replace(line, Edit::Type);
        notify();
        if (std::exchange(enter_waits_, false)) on_enter_();
    }

    bool key(const Event& e, Window&) override {
        refresh();
        enter_waits_ = false;
        if (!view_.compose.empty()) {
            enter_waits_ = on_enter_ && e.key == Key::Enter && !e.repeat && !e.ctrl && !e.alt && isHangul(view_.compose);
            return true;
        }
        if (e.alt) return false;
        if (e.key == Key::Enter && !e.ctrl) {
            if (!on_enter_) return false;
            if (!e.repeat) on_enter_();
            return true;
        }
        bool used = editKey(e);
        notify();
        return used;
    }

private:
    std::size_t indexAt(float x, float) override {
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

    std::size_t charAt(float x, float y) override {
        std::size_t pos = indexAt(x, y);
        if (pos > 0 && (pos == value_.size() || xOf(pos) > x)) pos = prevPos(value_, pos);
        return pos;
    }

    std::string clean(const std::string& text) const override { return singleLine(text); }

    float textY() const {
        Edges pad = padding();
        return rect.y + pad.top + (rect.height - pad.top - pad.bottom - textHeight(style_)) / 2;
    }

    float caretOffset() const { return textWidth(style_, value_.substr(0, view_.cursor) + view_.compose); }

    float xOf(std::size_t pos) const { return rect.x + padding().left - scroll_ + textWidth(style_, value_.substr(0, pos)); }

    std::function<void()> on_enter_;
    bool addOnSubmit(std::function<void()> f) override {
        chain(on_enter_, std::move(f));
        return true;
    }
    float scroll_ = 0;
};

class TextAreaBox : public TextBox {
public:
    TextAreaBox(std::string hint, std::string& value, int rows, std::function<void()> on_change, DocState* doc = nullptr) : TextBox(std::move(hint), value, std::move(on_change), doc), rows_(std::max(1, rows)) {
        parts.push_back(&bar_.node());
        parts.push_back(&side_bar_.node());
    }

    void syncParts() override {
        bar_.node().hovered = false;
        bar_.node().pressed = false;
        side_bar_.node().hovered = false;
        side_bar_.node().pressed = false;
    }

    void setWrapping(bool on) override { wrap_override_ = on; }

    int wrapping() const override { return wraps() ? 1 : 0; }

    void setZoomPercent(int percent) override { zoom_ = std::clamp(percent, 10, 500); }

    int zoomPercent() const override { return zoom_; }

    bool addOnZoom(std::function<void()> f) override {
        chain(on_zoom_, std::move(f));
        return true;
    }

    void measure(const TextStyle& style) override {
        refresh();
        css_size_ = style.size;
        style_ = zoomed(style);
        prepareParts(style);
        bar_.prepare(style);
        side_bar_.prepare(style);
        Edges pad = padding();
        rect.width = hasFont(style) ? kAreaWidth : kWidgetWidth;
        rect.height = hasFont(style) ? std::ceil(lineStep(style) * static_cast<float>(rows_)) + pad.top + pad.bottom : kWidgetHeight * static_cast<float>(rows_);
    }

    const char* type() const override { return "textarea"; }

    void place(float x, float y) override {
        rect.x = x;
        rect.y = y;
        wrap();
        float step = lineStep(style_);
        if (!wraps()) side_scroll_ = std::clamp(side_scroll_, 0.f, maxSideScroll());
        bool followed = std::exchange(followed_, false);
        bool moved = followed ? edits_ != followed_edits_ || !(view_ == followed_view_) : edits_ != placed_edits_ || !(view_ == placed_view_) || wraps() != placed_wrap_ || zoom_ != placed_zoom_;
        if (moved) {
            std::size_t k = lineOf(caretPos(), upstream());
            float top = static_cast<float>(k) * step;
            if (top < scroll_) scroll_ = top;
            if (top + step > scroll_ + innerHeight()) scroll_ = top + step - innerHeight();
            if (wraps()) {
                side_scroll_ = 0;
            } else {
                float at = xIn(k, caretPos()) - textLeft() + side_scroll_;
                if (at < side_scroll_) side_scroll_ = at;
                if (at + caretWidth() > side_scroll_ + innerWidth()) side_scroll_ = at + caretWidth() - innerWidth();
            }
        }
        scroll_ = std::clamp(scroll_, 0.f, maxScroll());
        side_scroll_ = wraps() ? 0 : std::clamp(side_scroll_, 0.f, maxSideScroll());
        float width = bar_.width();
        float top = rect.y + padding().top;
        bar_.place(Rect{std::round(rect.x + rect.width - (border().right + padding().right + width) / 2), top, width, innerHeight()}, innerHeight(), contentHeight(), scroll_);
        float thick = side_bar_.width();
        side_bar_.place(Rect{textLeft(), std::round(rect.y + rect.height - (border().bottom + padding().bottom + thick) / 2), innerWidth(), thick}, innerWidth(), contentWidth(), side_scroll_);
        placed_wrap_ = wraps();
        placed_zoom_ = zoom_;
        placed_edits_ = edits_;
        placed_view_ = view_;
    }

    void paint(DrawList& list, const TextStyle& base) const override {
        TextStyle style = zoomed(base);
        if (!hasFont(style)) return;

        Color ink = textColor(style, disabled);
        float left = textLeft();
        float top = rect.y + padding().top;
        float step = lineStep(style);
        float height = textHeight(style);
        list.pushClip(left, top, innerWidth(), innerHeight());
        paintUnder(list, style);
        std::size_t first = static_cast<std::size_t>(std::max(0.f, std::floor(scroll_ / step)));
        std::size_t lo = toShown(low());
        std::size_t hi = toShown(high());
        std::size_t mark = toShown(view_.cursor);
        std::size_t mark_end = mark + view_.compose.size();
        for (std::size_t k = first; k < lines_.size(); ++k) {
            float y = rowY(k);
            if (y - (step - height) / 2 > top + innerHeight()) break;
            const Line& line = lines_[k];
            if (lo != hi && lo <= line.end && hi > line.start) {
                std::size_t from = std::max(lo, line.start);
                std::size_t to = std::min(hi, line.end);
                float x1 = xIn(k, from);
                float x2 = xIn(k, to);
                if (hi > line.end && line.hard) x2 += std::max(4.f, textWidth(style, " "));
                if (x2 > x1) drawSelection(list, x1, y - (step - height) / 2, x2 - x1, step);
            }
            if (line.end > line.start) paintRow(list, style, k, y, ink);
            if (lo != hi && lo <= line.end && hi > line.start && select_.look.color && line.end > line.start) {
                float x1 = xIn(k, std::max(lo, line.start));
                float x2 = xIn(k, std::min(hi, line.end));
                list.pushClip(x1, y - (step - height) / 2, x2 - x1, step);
                drawText(list, style, lineX(k), y, laid_.substr(line.start, line.end - line.start), textColor(select_.styled(style), disabled));
                list.popClip();
            }
            if (mark_end > mark && mark < line.end && mark_end > line.start) {
                std::size_t from = std::max(mark, line.start);
                std::size_t to = std::min(mark_end, line.end);
                list.rect(xIn(k, from), y + height, xIn(k, to) - xIn(k, from), 1, ink);
            }
        }
        if (laid_.empty() && !hint_.empty()) {
            float x = left + std::max(0.f, innerWidth() - textWidth(style, hint_)) * align();
            drawText(list, style, x, rowY(0), hint_, hintColor(style));
        }
        if (focused) drawCaret(list, style, caret());
        list.popClip();
        paintGutter(list, style);
        if (contentHeight() > innerHeight() + kSlack) bar_.draw(list, style, false);
        if (!wraps() && contentWidth() > innerWidth() + kSlack) side_bar_.draw(list, style, false);
    }

    Rect caret() const override {
        std::size_t pos = caretPos();
        std::size_t k = lineOf(pos, upstream());
        float x = std::min(xIn(k, pos), textLeft() + innerWidth() - caretWidth());
        return Rect{x, rowY(k) - 1, caretWidth(), textHeight(style_) + 2};
    }

    bool changed() const override { return scroll_ != shown_scroll_ || side_scroll_ != shown_side_scroll_ || wraps() != placed_wrap_ || zoom_ != placed_zoom_ || TextBox::changed(); }

    void synced() override {
        shown_scroll_ = scroll_;
        shown_side_scroll_ = side_scroll_;
        TextBox::synced();
    }

    bool wheel(float x, float y, float amount) override {
        if (!rect.contains(x, y)) return false;
        if (wheel_zoom) {
            int next = std::clamp(zoom_ + (amount < 0 ? 10 : -10), 10, 500);
            if (amount == 0 || next == zoom_) return true;
            zoom_ = next;
            if (on_zoom_) on_zoom_();
            if (on_change_) on_change_();
            return true;
        }
        if (wheel_sideways && !wraps()) {
            float before = side_scroll_;
            side_scroll_ = std::clamp(side_scroll_ + amount, 0.f, maxSideScroll());
            return side_scroll_ != before;
        }
        float before = scroll_;
        scroll_ = std::clamp(scroll_ + amount, 0.f, maxScroll());
        return scroll_ != before;
    }

    void press(float x, float y, int clicks, bool shift) override {
        wrap();
        TextBox::press(x, y, clicks, shift);
        side(hit_upstream_ && view_.cursor == hit_pos_);
    }

    void drag(float x, float y) override {
        wrap();
        TextBox::drag(x, y);
        side(hit_upstream_ && view_.cursor == hit_pos_);
    }

    void insertText(const std::string& text) override {
        refresh();
        view_.compose.clear();
        std::string lines = multiLine(text);
        if (!lines.empty()) replace(lines, Edit::Type);
        if (std::exchange(enter_waits_, false)) replace(newline(), Edit::Type);
        notify();
    }

    int textLines() const override { return static_cast<int>(std::count(value_.begin(), value_.end(), '\n')) + 1; }

    int caretLine() const override {
        std::size_t at = std::min(view_.cursor, value_.size());
        return static_cast<int>(std::count(value_.begin(), value_.begin() + static_cast<std::ptrdiff_t>(at), '\n')) + 1;
    }

    int caretColumn() const override {
        std::size_t at = std::min(view_.cursor, value_.size());
        std::size_t start = std::string_view(value_).substr(0, at).rfind('\n') + 1;
        return static_cast<int>(std::count_if(value_.begin() + static_cast<std::ptrdiff_t>(start), value_.begin() + static_cast<std::ptrdiff_t>(at), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; })) + 1;
    }

    bool moveToLine(int n) override {
        refresh();
        if (n < 1 || n > textLines()) return false;
        std::size_t pos = 0;
        for (int k = 1; k < n; ++k) pos = value_.find('\n', pos) + 1;
        move(pos, false);
        return true;
    }

    bool key(const Event& e, Window&) override {
        refresh();
        wrap();
        bool used = handleKey(e);
        notify();
        return used;
    }

protected:
    float textLeft() const { return rect.x + padding().left + reserved(); }

    virtual std::string newline() const { return "\n"; }

    virtual void paintUnder(DrawList&, const TextStyle&) const {}

    virtual void paintRow(DrawList& list, const TextStyle& style, std::size_t k, float y, Color ink) const {
        const Line& line = lines_[k];
        drawText(list, style, lineX(k), y, laid_.substr(line.start, line.end - line.start), ink);
    }

    virtual void paintGutter(DrawList&, const TextStyle&) const {}

    struct Line {
        std::size_t start = 0;
        std::size_t end = 0;
        float width = 0;
        bool hard = true;
        std::size_t doc = 0;
    };

    bool handleKey(const Event& e) {
        enter_waits_ = false;
        if (!view_.compose.empty()) {
            enter_waits_ = e.key == Key::Enter && !e.repeat && !e.ctrl && !e.alt && isHangul(view_.compose);
            return true;
        }
        if (e.alt) return false;
        bool plain = !e.ctrl;
        switch (e.key) {
            case Key::Enter:
                if (!plain) return false;
                replace(newline(), Edit::Type);
                return true;
            case Key::Up:
            case Key::Down:
                if (!plain) return false;
                vertical(e.key == Key::Up ? -1 : 1, e.shift);
                return true;
            case Key::PageUp:
            case Key::PageDown:
                if (!plain) return false;
                vertical((e.key == Key::PageUp ? -1 : 1) * std::max(1, static_cast<int>(innerHeight() / lineStep(style_))), e.shift);
                return true;
            case Key::Home:
            case Key::End:
                if (!plain) break;
                {
                    std::size_t k = lineOf(view_.cursor, upstream());
                    bool home = e.key == Key::Home;
                    move(fromShown(home ? lines_[k].start : lines_[k].end), e.shift);
                    side(!home && !lines_[k].hard);
                }
                return true;
            default: break;
        }
        return editKey(e);
    }

    void vertical(int delta, bool shift) {
        std::size_t k = lineOf(view_.cursor, upstream());
        float left = textLeft();
        if (!(goal_set_ && goal_at_ == view_.cursor && goal_edits_ == edits_)) goal_ = xIn(k, view_.cursor) - left;
        long target = static_cast<long>(k) + delta;
        bool soft = false;
        std::size_t pos = 0;
        if (target < 0)
            pos = 0;
        else if (target >= static_cast<long>(lines_.size()))
            pos = value_.size();
        else
            pos = fromShown(nearest(static_cast<std::size_t>(target), left + goal_, soft));
        move(pos, shift);
        side(soft);
        goal_set_ = true;
        goal_at_ = view_.cursor;
        goal_edits_ = edits_;
    }

    void side(bool upstream) {
        upstream_ = upstream;
        side_at_ = view_.cursor;
        side_edits_ = edits_;
    }

    bool upstream() const { return upstream_ && side_at_ == view_.cursor && side_edits_ == edits_ && view_.compose.empty(); }

    std::size_t indexAt(float x, float y) override {
        wrap();
        float step = lineStep(style_);
        float row = step > 0 ? std::floor((y - rect.y - padding().top + scroll_) / step) : 0;
        std::size_t k = static_cast<std::size_t>(std::clamp(row, 0.f, static_cast<float>(lines_.size() - 1)));
        hit_pos_ = fromShown(nearest(k, x, hit_upstream_));
        return hit_pos_;
    }

    std::size_t charAt(float x, float y) override {
        std::size_t pos = indexAt(x, y);
        std::size_t k = lineOf(pos, hit_upstream_);
        if (pos > lines_[k].start && (pos >= lines_[k].end || xIn(k, pos) > x)) pos = prevPos(value_, pos);
        return pos;
    }

    std::pair<std::size_t, std::size_t> lineRange(std::size_t pos) const override {
        std::size_t from = pos == 0 ? std::string::npos : value_.rfind('\n', pos - 1);
        from = from == std::string::npos ? 0 : from + 1;
        std::size_t to = value_.find('\n', pos);
        return {from, to == std::string::npos ? value_.size() : to};
    }

    std::string clean(const std::string& text) const override { return multiLine(text); }

    std::size_t nearest(std::size_t k, float x, bool& soft_end) const {
        const Line& line = lines_[k];
        soft_end = false;
        float left = lineX(k);
        for (std::size_t i = line.start; i < line.end;) {
            std::size_t next = nextPos(laid_, i);
            float right = left + textWidth(style_, laid_.substr(i, next - i));
            if (x < (left + right) / 2) return i;
            left = right;
            i = next;
        }
        soft_end = !line.hard && line.end > line.start;
        return line.end;
    }

    std::size_t toShown(std::size_t pos) const { return pos > view_.cursor ? pos + view_.compose.size() : pos; }

    std::size_t fromShown(std::size_t pos) const {
        std::size_t size = view_.compose.size();
        if (pos <= view_.cursor) return pos;
        return pos < view_.cursor + size ? view_.cursor : pos - size;
    }

    std::size_t caretPos() const { return toShown(view_.cursor) + view_.compose.size(); }

    std::size_t lineOf(std::size_t pos, bool upstream) const {
        auto it = std::upper_bound(lines_.begin(), lines_.end(), pos, [](std::size_t p, const Line& line) { return p < line.start; });
        std::size_t k = it == lines_.begin() ? 0 : static_cast<std::size_t>(it - lines_.begin()) - 1;
        if (upstream && k > 0 && lines_[k].start == pos && !lines_[k - 1].hard) --k;
        return k;
    }

    float lineX(std::size_t k) const { return textLeft() + std::max(0.f, innerWidth() - lines_[k].width) * align() - side_scroll_; }

    bool wraps() const { return wrap_override_ ? *wrap_override_ : style_.wrap; }

    TextStyle zoomed(const TextStyle& base) const {
        TextStyle style = own(base);
        TextStyle out = style;
        out.size = std::max(1, static_cast<int>(std::lround(static_cast<float>(style.size) * static_cast<float>(zoom_) / 100.f)));
        out.line_px = style.line_px * static_cast<float>(zoom_) / 100.f;
        return out;
    }

    float contentWidth() const {
        float widest = 0;
        for (const Line& line : lines_) widest = std::max(widest, line.width);
        return widest + caretWidth();
    }

    float maxSideScroll() const { return std::max(0.f, contentWidth() - innerWidth()); }

    float xIn(std::size_t k, std::size_t pos) const {
        const Line& line = lines_[k];
        pos = std::clamp(pos, line.start, line.end);
        return lineX(k) + textWidth(style_, laid_.substr(line.start, pos - line.start));
    }

    float rowY(std::size_t k) const {
        float step = lineStep(style_);
        return rect.y + padding().top + static_cast<float>(k) * step - scroll_ + (step - textHeight(style_)) / 2;
    }

    float contentHeight() const { return static_cast<float>(lines_.size()) * lineStep(style_); }

    float maxScroll() const { return std::max(0.f, contentHeight() - innerHeight()); }

    void wrap() {
        std::string text = display();
        float width = wraps() ? innerWidth() : std::numeric_limits<float>::infinity();
        if (!lines_.empty() && text == laid_ && width == laid_width_ && style_.font == laid_font_ && style_.size == laid_size_ && style_.bold == laid_bold_) return;
        laid_ = std::move(text);
        laid_width_ = width;
        laid_font_ = style_.font;
        laid_size_ = style_.size;
        laid_bold_ = style_.bold;
        lines_.clear();
        for (std::size_t from = 0, doc = 0;; ++doc) {
            std::size_t end = std::min(laid_.find('\n', from), laid_.size());
            std::size_t at = lines_.size();
            breakLine(from, end, width);
            for (std::size_t k = at; k < lines_.size(); ++k) lines_[k].doc = doc;
            if (end == laid_.size()) break;
            from = end + 1;
        }
    }

    void breakLine(std::size_t from, std::size_t to, float width) {
        std::size_t start = from;
        std::size_t cut = from;
        float x = 0;
        float cut_x = 0;
        for (std::size_t i = from; i < to;) {
            std::size_t next = nextPos(laid_, i);
            float advance = textWidth(style_, laid_.substr(i, next - i));
            if (laid_[i] != ' ') {
                while (x + advance > width + kSlack && i > start) {
                    std::size_t at = cut > start ? cut : i;
                    lines_.push_back({start, at, textWidth(style_, laid_.substr(start, at - start)), false});
                    x -= cut > start ? cut_x : x;
                    start = cut = at;
                    cut_x = 0;
                }
            }
            x += advance;
            i = next;
            if (laid_[i - 1] == ' ') {
                cut = i;
                cut_x = x;
            }
        }
        lines_.push_back({start, to, textWidth(style_, laid_.substr(start, to - start)), true});
    }

    int rows_;
    ScrollBar bar_;
    ScrollBar side_bar_{true};
    std::optional<bool> wrap_override_;
    int zoom_ = 100;
    std::function<void()> on_zoom_;
    int placed_zoom_ = 100;
    bool placed_wrap_ = true;
    float side_scroll_ = 0;
    float shown_side_scroll_ = 0;
    std::vector<Line> lines_;
    std::string laid_;
    float laid_width_ = -1;
    const Font* laid_font_ = nullptr;
    int laid_size_ = 0;
    bool laid_bold_ = false;
    float scroll_ = 0;
    float shown_scroll_ = 0;
    std::size_t placed_edits_ = 0;
    View placed_view_ = view_;
    float goal_ = 0;
    bool goal_set_ = false;
    std::size_t goal_at_ = 0;
    std::size_t goal_edits_ = 0;
    bool upstream_ = false;
    std::size_t side_at_ = 0;
    std::size_t side_edits_ = 0;
    bool hit_upstream_ = false;
    std::size_t hit_pos_ = 0;
};

class EditorBox : public TextAreaBox {
public:
    explicit EditorBox(std::shared_ptr<DocState> doc) : TextAreaBox("", doc->text, 4, nullptr, doc.get()), doc_state_(std::move(doc)) {
        parts.push_back(&number_);
        parts.push_back(&line_);
        parts.push_back(&bracket_);
        parts.push_back(&pair_);
    }

    const char* type() const override { return "editor"; }

    void syncParts() override {
        TextAreaBox::syncParts();
        const std::vector<std::string>& names = doc_state_->color_names;
        for (std::size_t i = tokens_.size(); i < names.size(); ++i) {
            auto part = std::make_unique<Part>("token");
            part->names = {names[i]};
            parts.push_back(part.get());
            tokens_.push_back(std::move(part));
        }
    }

    void measure(const TextStyle& style) override {
        TextAreaBox::measure(style);
        for (Part* part : {&number_, &line_, &bracket_, &pair_}) part->prepare(style);
        for (const std::unique_ptr<Part>& token : tokens_) token->prepare(style);
    }

    void place(float x, float y) override {
        gutter_ = 0;
        if (number_.shown()) {
            TextStyle own = number_.styled(style_);
            int digits = 1;
            for (std::size_t n = doc_state_->lineStarts().size(); n >= 10; n /= 10) ++digits;
            float width = hasFont(own) ? textWidth(own, std::string(static_cast<std::size_t>(digits), '0')) : 0;
            gutter_ = std::clamp(std::ceil(number_.outerWidth(width)), 0.f, std::max(0.f, rect.width - padding().left - padding().right));
        }
        TextAreaBox::place(x, y);
        number_.at(rect.x + padding().left, rect.y + padding().top, gutter_, innerHeight());
        findBracket();
        placeMarks();
    }

    bool changed() const override { return doc_state_->colors_version != shown_colors_ || TextAreaBox::changed(); }

    void synced() override {
        shown_colors_ = doc_state_->colors_version;
        TextAreaBox::synced();
    }

    bool key(const Event& e, Window& window) override {
        if (e.key != Key::Tab || e.ctrl || e.alt || e.shift) return TextAreaBox::key(e, window);
        refresh();
        if (!view_.compose.empty()) return true;
        std::size_t from = lineRange(low()).first;
        std::size_t column = static_cast<std::size_t>(std::count_if(value_.begin() + static_cast<std::ptrdiff_t>(from), value_.begin() + static_cast<std::ptrdiff_t>(low()), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
        std::size_t tab = static_cast<std::size_t>(tabSize());
        replace(std::string(tab - column % tab, ' '), Edit::Type);
        notify();
        return true;
    }

protected:
    float reserved() const override { return gutter_; }

    std::string newline() const override {
        std::size_t at = low();
        std::size_t from = lineRange(at).first;
        std::size_t end = from;
        while (end < at && value_[end] == ' ') ++end;
        return "\n" + value_.substr(from, end - from);
    }

    std::string clean(const std::string& text) const override { return multiLine(text, tabSize()); }

    void paintUnder(DrawList& list, const TextStyle& style) const override {
        if (line_.rect.width > 0) line_.draw(list, style);
        if (bracket_.rect.width > 0) bracket_.draw(list, style);
        if (pair_.rect.width > 0) pair_.draw(list, style);
    }

    void paintRow(DrawList& list, const TextStyle& style, std::size_t k, float y, Color ink) const override {
        const Line& line = lines_[k];
        const std::vector<std::vector<ColorRange>>& colors = doc_state_->colors;
        const std::vector<std::size_t>& starts = doc_state_->lineStarts();
        if (line.doc >= colors.size() || colors[line.doc].empty() || line.doc >= starts.size()) {
            TextAreaBox::paintRow(list, style, k, y, ink);
            return;
        }
        std::size_t base = starts[line.doc];
        std::size_t length = (line.doc + 1 < starts.size() ? starts[line.doc + 1] - 1 : value_.size()) - base;
        auto edge = [&](int at) {
            std::size_t pos = static_cast<std::size_t>(std::clamp(at, 0, static_cast<int>(length)));
            while (pos < length && (static_cast<unsigned char>(value_[base + pos]) & 0xC0) == 0x80) ++pos;
            return toShown(base + pos);
        };
        auto draw = [&](std::size_t from, std::size_t to, Color color) {
            if (to > from) drawText(list, style, xIn(k, from), y, laid_.substr(from, to - from), color);
        };
        std::size_t pos = line.start;
        for (const ColorRange& range : colors[line.doc]) {
            std::size_t from = std::max(edge(range.start), pos);
            std::size_t to = std::min(edge(range.end), line.end);
            if (from >= to) continue;
            draw(pos, from, ink);
            draw(from, to, tokenColor(range.name, ink));
            pos = to;
        }
        draw(pos, line.end, ink);
    }

    void paintGutter(DrawList& list, const TextStyle& style) const override {
        if (gutter_ <= 0 || !number_.shown()) return;
        number_.draw(list, style);
        TextStyle own = number_.styled(style);
        if (!hasFont(own)) return;
        Color color = textColor(own, disabled);
        Rect in = number_.inner();
        float step = lineStep(style);
        float height = textHeight(style);
        list.pushClip(number_.rect.x, number_.rect.y, number_.rect.width, number_.rect.height);
        for (std::size_t k = static_cast<std::size_t>(std::max(0.f, std::floor(scroll_ / step))); k < lines_.size(); ++k) {
            float y = rowY(k);
            if (y - (step - height) / 2 > number_.rect.y + number_.rect.height) break;
            if (k > 0 && lines_[k - 1].doc == lines_[k].doc) continue;
            std::string label = std::to_string(lines_[k].doc + 1);
            drawText(list, own, in.x + in.width - textWidth(own, label), y + (height - textHeight(own)) / 2, label, color);
        }
        list.popClip();
    }

private:
    int tabSize() const { return look.tab_size > 0 ? look.tab_size : 4; }

    Color tokenColor(const std::string& name, Color ink) const {
        if (disabled) return ink;
        const std::vector<std::string>& names = doc_state_->color_names;
        std::size_t i = static_cast<std::size_t>(std::find(names.begin(), names.end(), name) - names.begin());
        if (i >= tokens_.size()) return ink;
        const Part& part = *tokens_[i];
        return !part.layout.hidden && part.look.color ? *part.look.color : ink;
    }

    void findBracket() {
        if (bracket_edits_ == edits_ && bracket_view_ == view_ && bracket_on_ == bracket_.shown()) return;
        bracket_edits_ = edits_;
        bracket_view_ = view_;
        bracket_on_ = bracket_.shown();
        bracket_at_ = match_at_ = std::string::npos;
        if (!bracket_on_ || low() != high() || !view_.compose.empty()) return;
        auto kind = [](char c) {
            switch (c) {
                case '(': return 1;
                case ')': return -1;
                case '[': return 2;
                case ']': return -2;
                case '{': return 3;
                case '}': return -3;
                default: return 0;
            }
        };
        const std::string& text = value_;
        std::size_t at = view_.cursor;
        std::size_t from = at > 0 && kind(text[at - 1]) ? at - 1 : at < text.size() && kind(text[at]) ? at : std::string::npos;
        if (from == std::string::npos) return;
        int want = kind(text[from]);
        int depth = 0;
        if (want > 0) {
            for (std::size_t i = from; i < text.size(); ++i) {
                int c = kind(text[i]);
                if (c == want) ++depth;
                if (c == -want && --depth == 0) {
                    bracket_at_ = from;
                    match_at_ = i;
                    return;
                }
            }
        } else {
            for (std::size_t i = from + 1; i-- > 0;) {
                int c = kind(text[i]);
                if (c == want) ++depth;
                if (c == -want && --depth == 0) {
                    bracket_at_ = from;
                    match_at_ = i;
                    return;
                }
            }
        }
    }

    void placeMarks() {
        float step = lineStep(style_);
        float lift = (step - textHeight(style_)) / 2;
        line_.at(0, 0, 0, 0);
        if (line_.shown() && !lines_.empty()) {
            std::size_t k = lineOf(caretPos(), upstream());
            std::size_t a = k;
            std::size_t b = k;
            while (a > 0 && lines_[a - 1].doc == lines_[k].doc) --a;
            while (b + 1 < lines_.size() && lines_[b + 1].doc == lines_[k].doc) ++b;
            line_.at(textLeft(), rowY(a) - lift, innerWidth(), step * static_cast<float>(b - a + 1));
        }
        auto mark = [&](Part& part, std::size_t pos) {
            part.at(0, 0, 0, 0);
            if (pos == std::string::npos || pos >= laid_.size()) return;
            std::size_t k = lineOf(pos, false);
            float x = xIn(k, pos);
            part.at(x, rowY(k) - lift, xIn(k, nextPos(laid_, pos)) - x, step);
        };
        mark(bracket_, bracket_at_);
        mark(pair_, match_at_);
    }

    std::shared_ptr<DocState> doc_state_;
    Part number_{"line-number"};
    Part line_{"current-line"};
    Part bracket_{"bracket"};
    Part pair_{"bracket"};
    std::vector<std::unique_ptr<Part>> tokens_;
    float gutter_ = 0;
    int shown_colors_ = 0;
    std::size_t bracket_edits_ = static_cast<std::size_t>(-1);
    View bracket_view_;
    bool bracket_on_ = false;
    std::size_t bracket_at_ = std::string::npos;
    std::size_t match_at_ = std::string::npos;
};

class SpinBox;

class SpinButton : public Part {
public:
    SpinButton(const char* name, SpinBox& owner, int direction) : Part(name, true), owner_(owner), direction_(direction) {}

    bool clickable() const override { return true; }

    void click() override;

    Node* focusTarget() override;

private:
    SpinBox& owner_;
    int direction_;
};

struct SpinText {
    std::string text;
};

class SpinBox : private SpinText, public InputBox {
public:
    SpinBox(std::function<double()> get, std::function<void(double)> set, std::function<double()> min, std::function<double()> max, double step, bool integral, std::function<void()> on_change)
        : InputBox("", SpinText::text, nullptr), get_(std::move(get)), set_(std::move(set)), min_(std::move(min)), max_(std::move(max)), step_(step > 0 ? step : 1), integral_(integral), on_change_(std::move(on_change)), up_("up", *this, 1), down_("down", *this, -1) {
        parts = {&caret_, &select_, &up_, &down_};
        last_ = get_();
        text = format(last_);
    }

    const char* type() const override { return "spin"; }

    void syncParts() override {
        double v = get_();
        up_.disabled = disabled || v >= high();
        down_.disabled = disabled || v <= low();
    }

    void measure(const TextStyle& style) override {
        double v = get_();
        if (v != last_) {
            if (!focused || text == format(last_)) text = format(v);
            last_ = v;
        }
        InputBox::measure(style);
        up_.prepare(style);
        down_.prepare(style);
        if (hasFont(style)) rect.width = kSpinWidth;
    }

    void place(float x, float y) override {
        InputBox::place(x, y);
        Edges b = border();
        float w = buttonWidth();
        float top = rect.y + b.top;
        float h = std::max(0.f, rect.height - b.top - b.bottom);
        float left = rect.x + rect.width - b.right - w;
        up_.at(left, top, w, std::round(h / 2));
        down_.at(left, top + std::round(h / 2), w, h - std::round(h / 2));
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        InputBox::paint(list, style);
        if (up_.shown()) up_.draw(list, style);
        if (down_.shown()) down_.draw(list, style);
    }

    Node* hit(float x, float y) override {
        if (!isEnabled() || layout.hidden) return nullptr;
        if (up_.shown() && up_.rect.contains(x, y)) return up_.disabled ? static_cast<Node*>(this) : &up_;
        if (down_.shown() && down_.rect.contains(x, y)) return down_.disabled ? static_cast<Node*>(this) : &down_;
        return rect.contains(x, y) ? this : nullptr;
    }

    bool changed() const override { return InputBox::changed() || get_() != last_; }

    void insertText(const std::string& typed) override {
        std::string kept;
        for (char c : typed)
            if ((c >= '0' && c <= '9') || c == '.' || c == ',' || c == '-' || c == '+') kept += c;
        if (!kept.empty()) InputBox::insertText(kept);
    }

    bool commit() override {
        bool composed = InputBox::commit();
        apply();
        return composed;
    }

    bool key(const Event& e, Window& window) override {
        if (!e.ctrl && !e.alt) {
            if (e.key == Key::Up || e.key == Key::Down) {
                stepBy(e.key == Key::Up ? 1 : -1);
                return true;
            }
            if (e.key == Key::PageUp || e.key == Key::PageDown) {
                stepBy(e.key == Key::PageUp ? 10 : -10);
                return true;
            }
            if (e.key == Key::Enter) {
                if (!e.repeat) apply();
                selectAll();
                return true;
            }
        }
        return InputBox::key(e, window);
    }

    void stepBy(int times) {
        apply();
        double v = get_() + step_ * times;
        double places = std::pow(10.0, decimals());
        if (!integral_) v = std::round(v * places) / places;
        put(v);
        selectAll();
    }

private:
    float reserved() const override { return buttonWidth(); }

    float buttonWidth() const {
        float up = up_.shown() ? up_.outerWidth(0) : 0;
        float down = down_.shown() ? down_.outerWidth(0) : 0;
        float w = std::max(up, down);
        return w > 0 ? w : 0;
    }

    double low() const { return std::min(min_(), max_()); }

    double high() const { return std::max(min_(), max_()); }

    int decimals() const {
        std::string s = formatNumber(step_);
        std::size_t point = s.find_first_of(".,");
        return point == std::string::npos ? 0 : static_cast<int>(s.size() - point - 1);
    }

    std::string format(double v) const { return integral_ ? formatNumber(std::round(v)) : formatNumber(v); }

    void apply() {
        std::string s = text;
        std::replace(s.begin(), s.end(), ',', '.');
        if (!s.empty() && s.front() == '+') s.erase(0, 1);
        double v = 0;
        auto [end, error] = std::from_chars(s.data(), s.data() + s.size(), v);
        if (s.empty() || error != std::errc() || end != s.data() + s.size() || !std::isfinite(v)) {
            text = format(get_());
            return;
        }
        put(v);
    }

    void put(double v) {
        v = std::clamp(v, low(), high());
        if (integral_) v = std::round(v);
        double before = get_();
        if (v != before) set_(v);
        last_ = get_();
        text = format(last_);
        if (last_ != before && on_change_) on_change_();
    }

    std::function<double()> get_;
    std::function<void(double)> set_;
    std::function<double()> min_;
    std::function<double()> max_;
    double step_;
    bool integral_;
    std::function<void()> on_change_;
    bool addOnChange(std::function<void()> f) override {
        chain(on_change_, std::move(f));
        return true;
    }
    bool addOnSubmit(std::function<void()>) override { return false; }
    double last_ = 0;
    SpinButton up_;
    SpinButton down_;
};

void SpinButton::click() {
    if (!disabled) owner_.stepBy(direction_);
}

Node* SpinButton::focusTarget() { return &owner_; }

}  // namespace

NodePtr detail::makeSpin(const Attrs& attrs, double min, double max, double value, bool integral) {
    auto number = std::make_shared<double>(integral ? std::round(value) : value);
    double* at = number.get();
    auto get = [at] { return *at; };
    auto set = [at, integral](double next) { *at = integral ? std::round(next) : next; };
    NodePtr node = std::make_unique<SpinBox>(get, set, [min] { return min; }, [max] { return max; }, integral ? 1 : 0.1, integral, nullptr);
    node->values.get_number = get;
    node->values.set_number = set;
    node->own = number;
    applyAttrs(*node, attrs);
    return node;
}

NodePtr input(Attrs attrs, detail::Name hint, std::string text) {
    auto value = std::make_shared<std::string>(std::move(text));
    NodePtr node = std::make_unique<InputBox>(hint.str(), *value, nullptr);
    node->values.text = value.get();
    node->own = value;
    applyAttrs(*node, attrs);
    return node;
}

NodePtr textarea(Attrs attrs, detail::Name hint, std::string text) {
    auto value = std::make_shared<std::string>(std::move(text));
    NodePtr node = std::make_unique<TextAreaBox>(hint.str(), *value, 4, nullptr);
    node->values.text = value.get();
    node->own = value;
    applyAttrs(*node, attrs);
    return node;
}

NodePtr editor(Attrs attrs, Document& doc) {
    NodePtr node = std::make_unique<EditorBox>(DocState::of(doc));
    applyAttrs(*node, attrs);
    return node;
}

Document::Document() : state_(std::make_shared<DocState>()) {}

Document::~Document() = default;

Document::Document(Document&& other) noexcept : state_(std::exchange(other.state_, std::make_shared<DocState>())) {}

Document& Document::operator=(Document&& other) noexcept {
    if (this != &other) state_ = std::exchange(other.state_, std::make_shared<DocState>());
    return *this;
}

const std::string& Document::text() const { return state_->text; }

void Document::setText(std::string text) {
    std::string clean = multiLine(text);
    DocState& doc = *state_;
    if (clean == doc.text) return;
    TextHistory& history = doc.history;
    history.redo.clear();
    history.undo.push_back({doc.text, 0, 0, history.at});
    if (history.undo.size() > kMaxUndo) history.undo.erase(history.undo.begin());
    history.last = TextEdit::None;
    history.at = ++history.next_at;
    doc.text = std::move(clean);
    doc.changed();
}

int Document::lineCount() const { return static_cast<int>(state_->lineStarts().size()); }

std::string_view Document::line(int index) const {
    const std::vector<std::size_t>& starts = state_->lineStarts();
    if (index < 0 || static_cast<std::size_t>(index) >= starts.size()) return {};
    std::size_t from = starts[static_cast<std::size_t>(index)];
    std::size_t to = static_cast<std::size_t>(index) + 1 < starts.size() ? starts[static_cast<std::size_t>(index) + 1] - 1 : state_->text.size();
    return std::string_view(state_->text).substr(from, to - from);
}

int Document::version() const { return state_->version; }

void Document::setSaved() {
    TextHistory& history = state_->history;
    history.saved_at = history.at;
    history.saved = state_->text;
    history.forced_modified = false;
}

bool Document::getModified() const {
    const TextHistory& history = state_->history;
    return history.at != history.saved_at && history.saved != state_->text;
}

void Document::onChange(std::function<void()> function) { state_->on_change = std::move(function); }

void Document::setColors(int line, std::vector<ColorRange> ranges) { state_->setColors(line, std::move(ranges)); }

}  // namespace cx::gui
