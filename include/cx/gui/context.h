#pragma once
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "draw.h"
#include "font.h"
#include "style.h"
#include "types.h"

namespace cx::gui {

using ID = uint32_t;
struct ScrollState;

enum class Key : int { Backspace, Delete, Left, Right, Home, End, Enter, Escape, Tab, Up, Down, A, C, V, X, Z, Y, Count };

// Filled by a platform backend between frames.
struct IO {
    Vec2 display_size{1280, 720};
    float dt = 1.f / 60.f;
    Vec2 mouse_pos{-1e6f, -1e6f};
    bool mouse_down[3] = {false, false, false};
    float mouse_wheel = 0;    // vertical, positive = away from the user (scroll up)
    float mouse_wheel_x = 0;  // horizontal
    bool shift = false;
    bool ctrl = false;        // Ctrl, or Cmd on macOS: used for shortcuts (A/C/X/V) and word-wise movement

    // Clipboard. Optional: without them the context uses a private clipboard.
    std::function<std::string()> clipboard_get;
    std::function<void(const std::string&)> clipboard_set;

    // IME composition (the text being composed, e.g. a half-typed Hangul syllable).
    // Set from SDL_TEXTEDITING / WM_IME_COMPOSITION; clear it when the text is committed.
    std::string composition;
    int composition_cursor = 0;  // caret position inside `composition`, in characters

    void addChar(uint32_t cp) { chars_.push_back(cp); }
    void addUtf8(std::string_view s);
    void addKey(Key k) { ++keys_[(int)k]; }  // counted, so several presses in one frame all count
    void setComposition(std::string_view utf8, int cursor_chars) {
        composition = std::string(utf8);
        composition_cursor = cursor_chars;
    }

private:
    friend class Context;
    std::vector<uint32_t> chars_;
    int keys_[(int)Key::Count] = {};
};

// Per-widget options. `cls` picks style classes ("primary", "danger muted", ...).
struct Opts {
    const char* cls = nullptr;
    float width = 0;   // 0 = automatic, >0 = pixels, <0 = fill the rest of the row
    float height = 0;  // 0 = from style
    bool disabled = false;
    bool wrap = true;  // inputMultiline only: wrap long lines at word boundaries (false = scroll sideways, e.g. for code)
};

struct WindowOpts {
    Vec2 pos{40, 40};  // initial position
    float width = 340;
    const char* cls = nullptr;
    bool movable = true;
    bool resizable = true;     // grab the bottom-right corner or the right/bottom edge
    float max_height = 0;      // 0 = grow with the content; otherwise scroll beyond this height
    float min_width = 160;
    bool* open = nullptr;      // non-null: a close button; clicking it sets *open = false. While *open is false the window is hidden and window() is false
    bool collapsible = false;  // an arrow in the title bar hides the body; window() is false while collapsed
    bool title_bar = true;     // false: no title bar (and so no close button, arrow or dragging)
};

struct PopupOpts {
    float width = 0;        // 0 = as wide as the content (at least min_width)
    float min_width = 120;
    float max_height = 300;  // the content scrolls beyond this height
    const char* cls = nullptr;
};

// Cursor shape the UI wants right now; the backend applies it (see Context::cursor()).
enum class Cursor { Arrow, IBeam, ResizeEW, ResizeNS, ResizeNWSE };

struct WindowInfo {
    Vec2 pos, size;
    float scroll = 0;        // current vertical scroll offset in pixels
    float max_scroll = 0;    // 0 = everything fits
    float scroll_x = 0;      // horizontal
    float max_scroll_x = 0;
};

class Context;

// Returned by window(), child(), menuBar(), menu(), popup(), treeNode(), columns() and table().
// It is true while the thing is shown (a closed window or menu is false). It ends the thing when it
// goes out of scope, so there is no end call to forget: `if (auto _ = ui.window("Title")) { ... }`.
class Scope {
public:
    Scope(Scope&& o) noexcept : ctx_(o.ctx_), end_(o.end_) { o.ctx_ = nullptr; }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    Scope& operator=(Scope&&) = delete;
    ~Scope();
    explicit operator bool() const { return ctx_ != nullptr; }

private:
    friend class Context;
    using EndFn = void (Context::*)();
    Scope(Context* ctx, EndFn end) : ctx_(ctx), end_(end) {}
    Context* ctx_;  // null when nothing is shown, so there is nothing to end
    EndFn end_;
};

class Context {
public:
    Context();
    ~Context();
    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;

    IO io;
    StyleSheet style;
    FontAtlas fonts;

    // Frame
    void newFrame();
    const DrawData& render();  // valid until the next render()
    bool wantCaptureMouse() const;     // the UI is using the mouse; don't pass it to the game
    bool wantCaptureKeyboard() const;  // a text field has focus
    Cursor cursor() const { return cursor_; }  // valid after the widgets of this frame were submitted
    // A text field has focus: start the platform's text input / IME, and place its candidate
    // window at imeRect() (screen coordinates of the caret).
    bool wantTextInput() const { return ime_active_; }
    Rect imeRect() const { return ime_rect_; }
    // Geometry/scroll of a window submitted last frame (e.g. to save and restore layouts).
    bool windowInfo(const char* title, WindowInfo& out) const;

    // Windows. Use `if (auto _ = ui.window("Title", {...})) { ...widgets... }`.
    // Windows with different titles are different windows; the title is the window's identity.
    Scope window(const char* title, const WindowOpts& o = {});

    // Scrollable sub-regions inside a window (or inside another child). size.x <= 0 fills the row.
    // Content wider/taller than the region scrolls (wheel, shift+wheel, scrollbars).
    Scope child(const char* id, Vec2 size, const Opts& o = {});

    // Widgets. The text after "##" in a label is part of the ID but is not displayed.
    void label(std::string_view text, const Opts& o = {});
    bool button(const char* label, const Opts& o = {});
    bool checkbox(const char* label, bool& value, const Opts& o = {});
    bool slider(const char* label, float& value, float min, float max, const char* fmt = "%.2f", const Opts& o = {});
    bool header(const char* label, bool& open, const Opts& o = {});  // returns `open`
    void progress(float fraction, const Opts& o = {});
    void separator();
    // A row that can be selected. Returns true when clicked.
    bool selectable(const char* label, bool selected, const Opts& o = {});
    // Scrolling list. `selected` is an index into `items` (-1 = none). Up/Down move the selection
    // while the list has focus. Returns true when the selection changed.
    bool listBox(const char* id, int& selected, const std::vector<std::string>& items, const Opts& o = {});

    // Text editing: selection (mouse drag, double/triple click, Shift+arrows), Ctrl+A/C/X/V, undo/redo (Ctrl+Z,
    // Ctrl+Shift+Z / Ctrl+Y), Ctrl+arrows/Backspace/Delete by word, IME composition shown inline.
    // Returns true when `value` changed.
    bool inputText(const char* label, std::string& value, const Opts& o = {});
    // Same, many lines (Enter inserts a newline). Long lines wrap at word boundaries unless Opts::wrap is false.
    bool inputMultiline(const char* label, std::string& value, const Opts& o = {});

    // Layout
    void sameLine(float spacing = -1);
    void space(float pixels);
    float availableWidth() const;

    // IDs
    void pushId(const char* s);
    void pushId(int i);
    void popId();

    // Last widget (handy for tests and for custom overlays)
    Rect lastItemRect() const { return last_rect_; }
    // The mouse is over the last widget.
    bool itemHovered() const;

    // More widgets
    // Selects `mine` when clicked. Returns true when the value changed.
    bool radioButton(const char* label, int& value, int mine, const Opts& o = {});
    // A drop-down list. `selected` is an index into `items` (-1 = none). Returns true when the selection changed.
    bool combo(const char* label, int& selected, const std::vector<std::string>& items, const Opts& o = {});
    // A row of tabs. `current` is the index of the selected tab. Returns true when it changed.
    // Show the content of the tab with an `if` on `current`.
    bool tabBar(const char* id, int& current, const std::vector<std::string>& labels, const Opts& o = {});
    // A node that opens and closes. True while it is open; the children go inside the `if`.
    Scope treeNode(const char* label, bool& open, const Opts& o = {});
    // A colour swatch that opens a colour picker. Returns true when the colour changed.
    bool colorEdit(const char* label, Color& color, const Opts& o = {});
    // A small box with text next to the mouse. Call it right after the widget it describes.
    void tooltip(std::string_view text);

    // Popups: a floating window that closes when the user clicks outside of it or presses Escape.
    void openPopup(const char* id);                // below the last widget
    void openPopupAt(const char* id, Vec2 pos);    // at a position, for example the mouse position
    void closePopup();
    bool popupOpen(const char* id) const;
    Scope popup(const char* id, const PopupOpts& o = {});  // true while the popup is open

    // Menus. The menu bar is a row at the top of a window.
    Scope menuBar();
    Scope menu(const char* label);  // true while the menu is open
    // A row in a menu. `shortcut` is shown at the right edge. Returns true when clicked.
    bool menuItem(const char* label, const char* shortcut = nullptr, const Opts& o = {});

    // Columns: the next widgets go into the next column. Call nextColumn() after every cell,
    // including the last one of a row. `ratios` are relative widths (empty = equal).
    Scope columns(int count, const std::vector<float>& ratios = {});
    void nextColumn();
    // Columns with a header row.
    Scope table(const std::vector<std::string>& headers, const std::vector<float>& ratios = {});

private:
    friend class Scope;
    Scope scoped(bool active, Scope::EndFn end) { return Scope(active ? this : nullptr, end); }
    bool begin(const char* title, const WindowOpts& o);
    void end();
    bool beginChild(const char* id, Vec2 size, const Opts& o);
    void endChild();
    bool treeRow(const char* label, bool& open, const Opts& o);
    void treePop();
    bool beginPopup(const char* id, const PopupOpts& o);
    void endPopup();
    bool beginMenuBar();
    void endMenuBar();
    bool beginMenu(const char* label);
    void endMenu();
    void beginColumns(int count, const std::vector<float>& ratios);
    void endColumns();
    void beginTable(const std::vector<std::string>& headers, const std::vector<float>& ratios);
    void endTable();

    struct Window;
    struct WidgetState;
    struct ChildState;
    struct ChildFrame;
    struct WheelRegion;
    struct Interact {
        bool hovered = false, held = false, pressed = false, clicked = false;
    };

    ID makeId(std::string_view s) const;
    Window& win() { return *cur_; }
    Rect allocate(Vec2 size);
    float resolveWidth(float requested, float automatic) const;
    // `clip`: ignore the mouse outside the window's scrolled content area (false for window chrome).
    Interact behavior(ID id, const Rect& r, bool disabled, bool clip = true);
    BoxStyle animStyle(ID id, const char* widget, const char* cls, uint32_t states);
    BoxStyle baseStyle(const char* widget, const char* cls, bool disabled) const;
    WidgetState& stateOf(ID id);
    void drawBox(DrawList& dl, Rect r, const BoxStyle& s, bool shadow = true);
    void drawTextCentered(DrawList& dl, Rect r, const BoxStyle& s, std::string_view text);

    // scrolling (shared by windows, child regions and multi-line text fields)
    void scrollBegin(ScrollState& s, ID id, bool clip = false);
    void scrollEnd(ScrollState& s, ID id, DrawList& dl, const Rect& view, Vec2 content, const BoxStyle& sb,
                   float inset_x, float inset_y);
    void registerWheelRegion(ID id, const Rect& visible, const ScrollState& s);
    bool beginChildEx(const char* id, Vec2 size, const char* widget, const Opts& o, bool focusable);

    bool textEdit(const char* label, std::string& text, const Opts& o, bool multiline);
    void openPopupId(ID pid, Vec2 pos, Rect anchor, bool menu);
    bool beginPopupId(ID pid, const PopupOpts& o);
    std::string clipboardGet();
    void clipboardSet(const std::string& s);

    std::unordered_map<ID, std::unique_ptr<Window>> windows_;
    std::unordered_map<ID, std::unique_ptr<WidgetState>> states_;
    std::unordered_map<ID, std::unique_ptr<ChildState>> children_;
    std::vector<ID> id_stack_;
    std::vector<Window*> window_stack_;
    std::vector<ChildFrame> child_stack_;
    std::vector<WheelRegion> wheel_prev_, wheel_cur_;
    Window* cur_ = nullptr;

    uint64_t frame_ = 0;
    int z_counter_ = 0;
    ID hovered_window_ = 0;
    ID active_id_ = 0;
    ID focus_id_ = 0;
    ID wheel_target_ = 0;
    bool mouse_pressed_ = false;
    bool prev_mouse_down_ = false;
    Vec2 prev_mouse_{0, 0};
    Vec2 mouse_delta_{0, 0};
    std::vector<uint32_t> frame_chars_;
    int frame_keys_[(int)Key::Count] = {};
    float frame_wheel_ = 0, frame_wheel_x_ = 0;
    Cursor cursor_ = Cursor::Arrow;
    bool ime_active_ = false;
    Rect ime_rect_;
    std::string clipboard_;
    double time_ = 0;
    Rect last_rect_;
    DrawData draw_data_;

    struct Columns {
        int count = 0, col = 0;
        std::vector<float> x, w;
        float row_top = 0, row_bottom = 0, saved_min_x = 0, saved_right = 0;
    };
    std::vector<Columns> columns_stack_;
    std::vector<float> indent_stack_;
    ID popup_id_ = 0;
    Vec2 popup_pos_{0, 0};
    Rect popup_anchor_;
    bool popup_fresh_ = false, popup_begin_ = false, popup_menu_ = false;
    Rect menubar_rect_;
    DrawList overlay_;
    ID tip_key_ = 0;
    float tip_time_ = 0;
};

}  // namespace cx::gui
