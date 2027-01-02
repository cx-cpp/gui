#pragma once
#include <concepts>
#include <cstdint>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>
#include <type_traits>
#include <utility>
#include <vector>

#include "cx/gui/app.hpp"
#include "cx/gui/document.hpp"
#include "cx/gui/draw.hpp"
#include "cx/gui/event.hpp"
#include "cx/gui/font.hpp"
#include "cx/gui/layout.hpp"
#include "cx/gui/look.hpp"
#include "cx/gui/renderer.hpp"
#include "cx/gui/text_file.hpp"
#include "cx/gui/window.hpp"

namespace cx::gui {

namespace detail {

struct Rect {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;

    bool contains(float px, float py) const { return px >= x && py >= y && px < x + width && py < y + height; }
};

struct Animation {
    double now = 0;
    bool enabled = false;
    bool active = false;
};

struct TextStyle {
    const Font* font = nullptr;
    int size = 16;
    std::optional<Color> color{};
    std::optional<Color> surface{};
    std::optional<Color> accent{};
    std::optional<ScrollColors> scrollbar{};
    Animation* animation = nullptr;
    TextAlign align = TextAlign::Left;
    bool color_state = false;
    const Font* bold_font = nullptr;
    bool bold = false;
    bool wrap = true;
    float line_scale = 1;
    float line_px = 0;
};

}  // namespace detail


namespace detail {
class Node;
class Motion;
struct Link;
}  // namespace detail

class NodePtr : public std::unique_ptr<detail::Node> {
public:
    using std::unique_ptr<detail::Node>::unique_ptr;
};

struct FindOptions {
    bool matchCase = false;
    bool backward = false;
    bool wrap = true;
};

struct TreeNode {
    std::string text;
    std::vector<TreeNode> children;
    bool open = false;
    int id = -1;
    bool operator==(const TreeNode&) const = default;
};

struct SidebarItem {
    std::string label;
    std::string icon;
};

struct Cell {
    Cell(const char* text = "", const char* icon = "") : text(text ? text : ""), icon(icon ? icon : "") {}
    Cell(std::string text, std::string icon = {}) : text(std::move(text)), icon(std::move(icon)) {}

    std::string text;
    std::string icon;

    bool operator==(const Cell&) const = default;
};

namespace detail {

class Name {
public:
    Name(std::nullptr_t) {}
    Name(const char* text) : set_(text != nullptr), text_(text ? text : "") {}
    Name(std::string text) : set_(true), text_(std::move(text)) {}
    Name(std::string_view text) : set_(true), text_(text) {}

    bool set() const { return set_; }
    const std::string& str() const { return text_; }

private:
    bool set_ = false;
    std::string text_;
};

using LabelPart = std::function<std::string()>;

struct Link {
    Node* node = nullptr;
    NodePtr pending;
};

struct TabList;
struct PageList;

struct Values {
    TabList* tab_list = nullptr;
    PageList* page_list = nullptr;
    std::string* text = nullptr;
    bool* flag = nullptr;
    int* index = nullptr;
    std::function<double()> get_number;
    std::function<void(double)> set_number;
    std::vector<std::string>* items = nullptr;
    std::vector<std::vector<Cell>>* rows = nullptr;
    std::vector<TreeNode>* tree = nullptr;
    std::vector<SidebarItem>* sidebar = nullptr;
};

std::shared_ptr<Link> linkTo(Node* node);

enum class Pane { None, First, Second };

}  // namespace detail

struct Attrs {
    detail::Name id = nullptr;
    detail::Name cls = nullptr;
};

struct ButtonAttrs {
    detail::Name id = nullptr;
    detail::Name cls = nullptr;
    detail::Name tooltip = nullptr;
};

namespace detail {

class Node {
public:
    Node();
    virtual ~Node();

    Rect rect;
    bool pressed = false;
    bool hovered = false;
    bool open = false;
    bool disabled = false;
    bool focused = false;
    const bool* enabled_flag = nullptr;
    bool fixed_enabled = true;
    std::function<bool()> enabled_when;
    std::function<void(const std::vector<std::string>&)> on_drop;
    std::function<std::vector<std::string>()> on_drag_out;
    std::shared_ptr<std::function<void()>> user_on[6];
    std::shared_ptr<std::function<void(int)>> user_index[6];
    std::size_t page_cursor = static_cast<std::size_t>(-1);
    std::shared_ptr<std::function<void(const std::string&)>> user_key;
    Key mnemonic = Key::None;
    std::string id;
    Values values;
    std::shared_ptr<void> own;
    bool page_hooked = false;
    std::weak_ptr<Link> link;
    bool shown_enabled = true;
    std::function<bool()> visible_when;
    bool shown_visible = true;
    std::vector<NodePtr> children;
    std::vector<Node*> parts;
    const char* part_name = nullptr;
    bool authored = false;
    bool own_color = false;
    std::vector<std::string> names;
    Layout layout;
    Look look;
    mutable std::unique_ptr<Motion> motion;
    float natural_width = 0;
    float natural_height = 0;
    float narrow_width = 0;
    float broken_width = 0;
    float font_size = 16;

    virtual const char* type() const;
    virtual const char* alias() const;
    virtual void syncParts();
    virtual bool checked() const;
    virtual bool expanded() const;
    virtual bool collapsed() const;
    virtual bool shades() const;
    virtual Cursor defaultCursor() const;
    virtual bool shows(float x, float y) const;
    GradientPtr gradient() const;
    virtual bool stretches() const;
    virtual bool shrinks(bool vertical) const;
    virtual bool fitsParent() const;
    virtual Edges defaultPadding() const;
    virtual float heightFor(float width);
    virtual float narrowWidth(bool broken) const;
    virtual Edges defaultBorder() const;
    virtual Color defaultBorderColor(const TextStyle& style) const;
    virtual std::optional<Color> background(const TextStyle& style) const;
    virtual Edges border() const;
    virtual void paintBox(DrawList& list, const TextStyle& style) const;
    void drawBox(DrawList& list, const TextStyle& style, const Rect& area, std::optional<Color> fill, const GradientPtr& gradient, const Edges& widths, bool with_image = true) const;
    void drawFill(DrawList& list, const Rect& area, std::optional<Color> fill, const GradientPtr& gradient, const Edges& widths, bool with_image) const;
    void drawBorder(DrawList& list, const TextStyle& style, const Rect& area, const Edges& widths) const;
    virtual BoxShape shapeOf(const Rect& area) const;
    void draw(DrawList& list, const TextStyle& parent) const;
    void prepare(const TextStyle& parent);
    TextStyle styled(const TextStyle& parent) const;
    Edges borderOr(const Edges& fallback) const;
    Edges padding() const;
    float resolve(const Length& length, float parent, float fallback) const;

    virtual void measure(const TextStyle& style);
    virtual void place(float x, float y);
    virtual void paint(DrawList& list, const TextStyle& style) const;
    virtual bool clickable() const;
    virtual void click();
    virtual bool changed() const;
    virtual void synced();
    virtual Node* hit(float x, float y);

    bool isEnabled() const { return (!enabled_flag || *enabled_flag) && (!enabled_when || enabled_when()); }
    void updateEnabled(bool parent_enabled);
    bool needsPaint() const;

    virtual bool focusable() const;
    virtual Rect outlineRect() const;
    virtual bool takesText() const;
    virtual bool hasHint() const;
    virtual Rect caret() const;
    virtual void press(float x, float y, int clicks, bool shift);
    virtual void drag(float x, float y);
    virtual bool wheel(float x, float y, float amount);
    virtual bool reveal(const Node* target);
    virtual void selectAll();
    virtual void insertText(const std::string& text);
    virtual void compose(const std::string& text);
    virtual bool commit();
    virtual bool key(const Event& e, Window& window);
    virtual Node* focusTarget();

    virtual bool opensPopup() const;
    virtual void openPopup();
    virtual bool openEntry(Node* target);
    virtual const Rect* openSibling(const Node* target) const;
    virtual Node* findShortcut(const Event& e);
    virtual void layoutOverlay(const TextStyle& style, const Size& viewport);
    virtual void paintOverlay(DrawList& list, const TextStyle& style) const;
    virtual Node* hitOverlay(float x, float y);
    virtual bool overlayContains(float x, float y) const;
    virtual bool hasOpenPopup() const;
    virtual void closePopups();
    virtual void setIcon(NodePtr icon);
    virtual void setPaneMin(float first, float second);
    virtual void setCollapsible(Pane pane, bool* collapsed);
    virtual void setClosable(std::function<void()> on_close);
    virtual void setDirty(bool* flag);
    virtual bool addOnClick(std::function<void()> callback);
    virtual bool addOnChange(std::function<void()> callback);
    virtual bool addOnSubmit(std::function<void()> callback);
    virtual bool addOnOpen(std::function<void()> callback);
    virtual bool addOnClose(std::function<void()> callback);
    virtual bool addOnTabClose(std::function<void(int)> callback);
    virtual bool addOnPageChange(std::function<void(int)> callback);
    virtual bool addOnZoom(std::function<void()> callback);
    virtual bool addOnPageZoom(std::function<void(int)> callback);
    virtual bool editCommand(Key key);
    virtual unsigned editState() const;
    virtual bool findText(const std::string& text, const FindOptions& options);
    virtual void setModified(bool modified);
    virtual void markSaved();
    virtual bool unsaved() const;
    virtual void replaceText(const std::string& text);
    virtual std::string selection() const;
    virtual int textLines() const;
    virtual int caretLine() const;
    virtual int caretColumn() const;
    virtual void setZoomPercent(int percent);
    virtual void setFontFamily(const std::string& family);
    virtual std::string fontFamily() const;
    virtual void setFontPixels(int size);
    virtual int fontPixels() const;
    virtual std::string fontError() const;
    virtual int zoomPercent() const;
    virtual std::size_t cursorAt() const;
    virtual void setWrapping(bool on);
    virtual int wrapping() const;
    virtual bool moveToLine(int n);
    virtual int replaceAllText(const std::string& find, const std::string& with, const FindOptions& options);
    bool visibilityChanged() const;
    virtual void setShortcut(const std::string& keys);
    virtual std::string shortcutError() const;
    static void chain(std::function<void()>& slot, std::function<void()> callback);
};

}  // namespace detail

namespace detail {
class StyleSheet;
struct StyleWatch;
template <class V>
concept HandlerValue = std::is_arithmetic_v<V> || std::is_enum_v<V>;
NodePtr makeBox(const char* type, bool row, const Attrs& attrs);
NodePtr makeWindowPart(const char* type, const Attrs& attrs);
NodePtr makeMenu(const Attrs& attrs, const Name& label, bool nested);
NodePtr makeContextMenu(const Attrs& attrs, std::string target);
void addChild(Node& parent, NodePtr child);

template <class... Children>
NodePtr fill(NodePtr node, Children... children) {
    static_assert((std::is_same_v<std::remove_cvref_t<Children>, NodePtr> && ...), "this widget takes widgets as its children");
    (addChild(*node, NodePtr(std::move(children))), ...);
    return node;
}
}  // namespace detail

template <class... Children>
NodePtr row(Attrs attrs, Children... children) {
    return detail::fill(detail::makeBox("row", true, attrs), std::move(children)...);
}

template <class... Children>
NodePtr column(Attrs attrs, Children... children) {
    return detail::fill(detail::makeBox("column", false, attrs), std::move(children)...);
}

template <class... Children>
NodePtr grid(Attrs attrs, Children... children) {
    return detail::fill(detail::makeBox("grid", false, attrs), std::move(children)...);
}

NodePtr hsplit(Attrs attrs, NodePtr first, NodePtr second);
NodePtr vsplit(Attrs attrs, NodePtr first, NodePtr second);
NodePtr spacer();

NodePtr collapse(Attrs attrs, detail::Name label, bool open, NodePtr child);
NodePtr pages(Attrs attrs, std::vector<NodePtr> items, int index);

NodePtr label(Attrs attrs, detail::Name text);
NodePtr icon(const std::string& source);
NodePtr image(Attrs attrs, const std::string& path);
NodePtr separator();
NodePtr progress(Attrs attrs, double min, double max);

NodePtr button(ButtonAttrs attrs, detail::Name label, detail::Name icon);

NodePtr input(Attrs attrs, detail::Name hint, std::string text);
NodePtr textarea(Attrs attrs, detail::Name hint, std::string text);
NodePtr editor(Attrs attrs, Document& doc);
NodePtr checkbox(Attrs attrs, detail::Name text, bool checked);
NodePtr toggle(Attrs attrs, detail::Name text, bool checked);
NodePtr radio(Attrs attrs, std::vector<std::string> items, int index);
NodePtr dropdown(Attrs attrs, std::vector<std::string> items, int index);

namespace detail {
NodePtr makeSlider(const Attrs& attrs, double min, double max, double value, bool integral);
NodePtr makeSpin(const Attrs& attrs, double min, double max, double value, bool integral);

template <class T>
inline constexpr bool is_number = std::is_arithmetic_v<std::remove_cvref_t<T>> && !std::is_same_v<std::remove_cvref_t<T>, bool>;

template <class Min, class Max, class Value>
inline constexpr bool all_integral = std::is_integral_v<Min> && std::is_integral_v<Max> && std::is_integral_v<Value>;
}  // namespace detail

template <class Min, class Max, class Value>
    requires(detail::is_number<Min> && detail::is_number<Max> && detail::is_number<Value>)
NodePtr slider(Attrs attrs, Min min, Max max, Value value) {
    return detail::makeSlider(attrs, static_cast<double>(min), static_cast<double>(max), static_cast<double>(value), detail::all_integral<Min, Max, Value>);
}

template <class Min, class Max, class Value>
    requires(detail::is_number<Min> && detail::is_number<Max> && detail::is_number<Value>)
NodePtr spin(Attrs attrs, Min min, Max max, Value value) {
    return detail::makeSpin(attrs, static_cast<double>(min), static_cast<double>(max), static_cast<double>(value), detail::all_integral<Min, Max, Value>);
}

NodePtr list(Attrs attrs, std::vector<std::string> items, int index);
NodePtr table(Attrs attrs, std::vector<std::string> headers, std::vector<std::vector<Cell>> rows, int index);

namespace detail {
std::vector<std::vector<Cell>> toCells(const std::vector<std::vector<std::string>>& rows);
}  // namespace detail

template <class R>
    requires std::same_as<std::remove_cvref_t<R>, std::vector<std::vector<std::string>>>
NodePtr table(Attrs attrs, std::vector<std::string> headers, R&& rows, int index) {
    return table(std::move(attrs), std::move(headers), detail::toCells(rows), index);
}
NodePtr tree(Attrs attrs, std::vector<TreeNode> nodes, int index);

NodePtr tabBar(Attrs attrs, std::vector<std::string> tabs, int index);
NodePtr sidebar(Attrs attrs, std::vector<SidebarItem> items, int index);

NodePtr item(Attrs attrs, detail::Name label, detail::Name icon);
NodePtr itemList(Attrs attrs, std::vector<std::string> items);
NodePtr checkItem(Attrs attrs, detail::Name label, bool checked);

template <class... Children>
NodePtr submenu(Attrs attrs, detail::Name label, Children... children) {
    return detail::fill(detail::makeMenu(attrs, label, true), std::move(children)...);
}

NodePtr dialog(Attrs attrs, detail::Name title, NodePtr child);

template <class... Children>
NodePtr menu(Attrs attrs, detail::Name label, Children... children) {
    return detail::fill(detail::makeMenu(attrs, label, false), std::move(children)...);
}

template <class... Children>
NodePtr contextMenu(Attrs attrs, std::string target, Children... children) {
    return detail::fill(detail::makeContextMenu(attrs, std::move(target)), std::move(children)...);
}

template <class... Children>
NodePtr menuBar(Attrs attrs, Children... children) {
    return detail::fill(detail::makeWindowPart("menubar", attrs), std::move(children)...);
}

template <class... Children>
NodePtr titleBar(Attrs attrs, Children... children) {
    return detail::fill(detail::makeWindowPart("titlebar", attrs), std::move(children)...);
}

template <class... Children>
NodePtr statusBar(Attrs attrs, Children... children) {
    return detail::fill(detail::makeWindowPart("statusbar", attrs), std::move(children)...);
}

class Ui;
class Pages;
struct FrameProbe;

class TextArea {
public:
    TextArea() = default;
    explicit operator bool() const;
    std::string getText() const;
    void setText(std::string text) const;
    void setSaved() const;
    bool getModified() const;
    void undo() const;
    void redo() const;
    void cut() const;
    void copy() const;
    void paste() const;
    void selectAll() const;
    std::string getSelection() const;
    bool canUndo() const;
    bool canRedo() const;
    bool find(const std::string& text, FindOptions options) const;
    void replace(const std::string& text) const;
    int replaceAll(const std::string& find, const std::string& with, FindOptions options) const;
    int getLineCount() const;
    int getCursorLine() const;
    int getCursorColumn() const;
    bool goToLine(int line) const;
    void setWordWrap(bool on) const;
    void setFont(const std::string& family) const;
    void setFontSize(int size) const;
    std::string getFont() const;
    int getFontSize() const;
    int getZoom() const;
    void setZoom(int percent) const;

private:
    friend class Ui;
    friend class Pages;
    explicit TextArea(std::shared_ptr<detail::Link> link) : link_(std::move(link)) {}
    detail::Node* node() const { return link_ ? link_->node : nullptr; }
    std::shared_ptr<detail::Link> link_;
};

class Input {
public:
    Input() = default;
    explicit operator bool() const;
    void undo() const;
    void redo() const;
    void cut() const;
    void copy() const;
    void paste() const;
    void selectAll() const;
    std::string getSelection() const;
    bool canUndo() const;
    bool canRedo() const;
    bool find(const std::string& text, FindOptions options) const;
    void replace(const std::string& text) const;
    int replaceAll(const std::string& find, const std::string& with, FindOptions options) const;
    void setFont(const std::string& family) const;
    void setFontSize(int size) const;

private:
    friend class Ui;
    explicit Input(std::shared_ptr<detail::Link> link) : link_(std::move(link)) {}
    detail::Node* node() const { return link_ ? link_->node : nullptr; }
    std::shared_ptr<detail::Link> link_;
};

class Editor {
public:
    Editor() = default;
    explicit operator bool() const;
    void undo() const;
    void redo() const;
    void cut() const;
    void copy() const;
    void paste() const;
    void selectAll() const;
    std::string getSelection() const;
    bool canUndo() const;
    bool canRedo() const;
    bool find(const std::string& text, FindOptions options) const;
    void replace(const std::string& text) const;
    int replaceAll(const std::string& find, const std::string& with, FindOptions options) const;
    int getCursorLine() const;
    int getCursorColumn() const;
    bool goToLine(int line) const;

private:
    friend class Ui;
    explicit Editor(std::shared_ptr<detail::Link> link) : link_(std::move(link)) {}
    detail::Node* node() const { return link_ ? link_->node : nullptr; }
    std::shared_ptr<detail::Link> link_;
};

class TabBar {
public:
    TabBar() = default;
    explicit operator bool() const;
    void add(std::string title) const;
    void remove(int index) const;
    void close(int index) const;
    int getCount() const;
    std::string getTitle(int index) const;
    void setTitle(int index, std::string title) const;
    void setDirty(int index, bool dirty) const;
    bool getDirty(int index) const;
    std::string getData(int index) const;
    void setData(int index, std::string data) const;

private:
    friend class Ui;
    explicit TabBar(std::shared_ptr<detail::Link> link) : link_(std::move(link)) {}
    detail::Node* node() const { return link_ ? link_->node : nullptr; }
    std::shared_ptr<detail::Link> link_;
};

class Pages {
public:
    Pages() = default;
    explicit operator bool() const;
    int getCurrent() const;
    int getCount() const;
    void add(NodePtr page) const;
    void remove(int index) const;
    TextArea findTextarea(int index) const;
    TextArea findTextarea(std::nullptr_t) const;

private:
    friend class Ui;
    Pages(Ui* ui, std::shared_ptr<detail::Link> link) : ui_(ui), link_(std::move(link)) {}
    detail::Node* node() const { return link_ ? link_->node : nullptr; }
    Ui* ui_ = nullptr;
    std::shared_ptr<detail::Link> link_;
};

class Component {
public:
    Component(std::function<NodePtr()> make, std::function<void(Ui&)> behave = nullptr);
    void attach(Ui& ui) const;

private:
    std::function<NodePtr()> make_;
    std::function<void(Ui&)> behave_;
};

class Poster {
public:
    bool operator()(std::function<void()> function) const;
    explicit operator bool() const;

private:
    friend class Ui;
    struct Mailbox;
    std::shared_ptr<Mailbox> box_;
};

namespace detail {
struct UiAccess;
}  // namespace detail

class Ui {
public:
    Ui(Window& window, Renderer& renderer);
    ~Ui();
    Ui(const Ui&) = delete;
    Ui& operator=(const Ui&) = delete;

    void add(NodePtr node);
    void run();

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && (std::is_invocable_v<F&, Ui&, int, V...> || std::is_invocable_v<F&, Ui&, V...>))
    void onClick(const std::string& id, F function, V... value) {
        if constexpr (std::is_invocable_v<F&, Ui&, int, V...>)
            bindIndex(id, On::Click, wrapWith<int>(std::move(function), value...));
        else
            bind(id, On::Click, wrap(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, V...>)
    void onChange(const std::string& id, F function, V... value) {
        bind(id, On::Change, wrap(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, V...>)
    void onSubmit(const std::string& id, F function, V... value) {
        bind(id, On::Submit, wrap(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && (std::is_invocable_v<F&, Ui&, int, V...> || std::is_invocable_v<F&, Ui&, V...>))
    void onOpen(const std::string& id, F function, V... value) {
        if constexpr (std::is_invocable_v<F&, Ui&, int, V...>)
            bindIndex(id, On::Open, wrapWith<int>(std::move(function), value...));
        else
            bind(id, On::Open, wrap(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && (std::is_invocable_v<F&, Ui&, int, V...> || std::is_invocable_v<F&, Ui&, V...>))
    void onClose(const std::string& id, F function, V... value) {
        if constexpr (std::is_invocable_v<F&, Ui&, int, V...>)
            bindIndex(id, On::Close, wrapWith<int>(std::move(function), value...));
        else
            bind(id, On::Close, wrap(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && (std::is_invocable_v<F&, Ui&, int, V...> || std::is_invocable_v<F&, Ui&, V...>))
    void onZoom(const std::string& id, F function, V... value) {
        if constexpr (std::is_invocable_v<F&, Ui&, int, V...>)
            bindIndex(id, On::Zoom, wrapWith<int>(std::move(function), value...));
        else
            bind(id, On::Zoom, wrap(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && (std::is_invocable_v<F&, Ui&, int, V...> || std::is_invocable_v<F&, Ui&, V...>))
    void onCursor(const std::string& id, F function, V... value) {
        if constexpr (std::is_invocable_v<F&, Ui&, int, V...>)
            bindCursor(id, wrapWith<int>(std::move(function), value...));
        else
            bindCursor(id, [call = wrap(std::move(function), value...)](int) { call(); });
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, const std::string&, V...>)
    void onKey(const std::string& id, F function, V... value) {
        bindKey(id, wrapWith<const std::string&>(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, const std::vector<std::string>&, V...>)
    void onDrop(const std::string& id, F function, V... value) {
        bindFiles(id, wrapWith<const std::vector<std::string>&>(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_r_v<std::vector<std::string>, F&, Ui&, V...>)
    void onDragOut(const std::string& id, F function, V... value) {
        bindDragOut(id, [this, function = std::move(function), ... value = value]() mutable { return std::vector<std::string>(function(*this, V(value)...)); });
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, V...>)
    void every(int milliseconds, F function, V... value) {
        addTimer(milliseconds, wrap(std::move(function), value...));
    }

    void change(const std::string& id, const std::string& text);
    void change(const std::string& id, const char* text);
    void change(const std::string& id, bool checked);
    void change(const std::string& id, int index);
    void change(const std::string& id, double number);
    void change(const std::string& id, std::vector<std::string> items);
    void change(const std::string& id, std::vector<int> indices);
    void change(const std::string& id, std::vector<std::vector<Cell>> rows);

    template <class R>
        requires std::same_as<std::remove_cvref_t<R>, std::vector<std::vector<std::string>>>
    void change(const std::string& id, R&& rows) {
        change(id, detail::toCells(rows));
    }
    void change(const std::string& id, std::vector<TreeNode> nodes);
    void change(const std::string& id, std::vector<SidebarItem> items);
    void change(const std::string& id, std::vector<NodePtr> children);

    std::string getText(const std::string& id);
    bool getChecked(const std::string& id);
    int getIndex(const std::string& id);
    std::vector<int> getIndices(const std::string& id);
    std::vector<std::string> getRow(const std::string& id);
    double getNumber(const std::string& id);

    void setEnabled(const std::string& id, bool enabled);
    void setVisible(const std::string& id, bool visible);
    void setTooltip(const std::string& id, const std::string& text);
    void setShortcut(const std::string& id, const std::string& keys);
    void setFocus(const std::string& id);

    TextArea findTextarea(const std::string& id);
    Input findInput(const std::string& id);
    Editor findEditor(const std::string& id);
    TabBar findTabBar(const std::string& id);
    Pages findPages(const std::string& id);

    template <class T>
    T& state() {
        std::shared_ptr<void>& slot = states_[std::type_index(typeid(T))];
        if (!slot) slot = std::make_shared<T>();
        return *static_cast<T*>(slot.get());
    }

    void close();
    std::string getWindowState() const;
    bool setWindowState(const std::string& state);
    App& app() const;
    bool openNew();

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, const std::string&, V...>)
    void openFile(F function, V... value) {
        showDialog(detail::FileDialog::Open, {}, {}, wrapPath(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, const std::string&, V...>)
    void openFile(std::vector<FileFilter> filters, F function, V... value) {
        showDialog(detail::FileDialog::Open, std::move(filters), {}, wrapPath(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, const std::vector<std::string>&, V...>)
    void openFiles(F function, V... value) {
        showDialog(detail::FileDialog::OpenMany, {}, {}, wrapWith<const std::vector<std::string>&>(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, const std::vector<std::string>&, V...>)
    void openFiles(std::vector<FileFilter> filters, F function, V... value) {
        showDialog(detail::FileDialog::OpenMany, std::move(filters), {}, wrapWith<const std::vector<std::string>&>(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, const std::string&, V...>)
    void saveFile(std::string name, F function, V... value) {
        showDialog(detail::FileDialog::Save, {}, std::move(name), wrapPath(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, const std::string&, V...>)
    void saveFile(std::vector<FileFilter> filters, std::string name, F function, V... value) {
        showDialog(detail::FileDialog::Save, std::move(filters), std::move(name), wrapPath(std::move(function), value...));
    }

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, const std::string&, V...>)
    void openFolder(F function, V... value) {
        showDialog(detail::FileDialog::Folder, {}, {}, wrapPath(std::move(function), value...));
    }

    std::string getClipboard() const;
    void setClipboard(const std::string& text);

    void toast(const std::string& text, int milliseconds = 3000);

    template <class F, detail::HandlerValue... V>
        requires(sizeof...(V) <= 1 && std::is_invocable_v<F&, Ui&, int, V...>)
    void ask(std::string text, std::vector<std::string> buttons, F function, V... value) {
        showAsk(std::move(text), std::move(buttons), wrapWith<int>(std::move(function), value...));
    }

    bool loadStyle(const std::string& path);
    bool watchStyle(const std::string& path);
    bool setStyle(const std::string& css);
    std::string getError() const;

    void post(std::function<void()> function);
    Poster poster() const;
    void inspect(bool on);
    void setFont(const Font& font, int size = 16);
    void setBoldFont(const Font& font);

private:
    friend class App;
    friend class Window;
    friend class Pages;
    friend class Component;
    friend struct FrameProbe;
    friend struct detail::UiAccess;
    enum class On { Click, Change, Submit, Open, Close, Zoom };
    struct Fonts;
    struct Ask;
    struct Timer {
        double interval = 0;
        double next = 0;
        std::function<void()> function;
    };

    template <class F, class... V>
    std::function<void()> wrap(F function, V... value) {
        return [this, function = std::move(function), ... value = value]() mutable { function(*this, V(value)...); };
    }

    template <class R, class F, class... V>
    std::function<void(R)> wrapWith(F function, V... value) {
        return [this, function = std::move(function), ... value = value](R result) mutable { function(*this, result, V(value)...); };
    }

    template <class F, class... V>
    std::function<void(const std::string&)> wrapPath(F function, V... value) {
        return wrapWith<const std::string&>(std::move(function), value...);
    }

    void bind(const std::string& id, On event, std::function<void()> function);
    void bindIndex(const std::string& id, On event, std::function<void(int)> function);
    void bindFiles(const std::string& id, std::function<void(const std::vector<std::string>&)> function);
    void bindDragOut(const std::string& id, std::function<std::vector<std::string>()> function);
    void dragOut(float x, float y);
    void bindCursor(const std::string& id, std::function<void(int)> function);
    void bindKey(const std::string& id, std::function<void(const std::string&)> function);
    bool tellKey(const Event& e);
    void tellCursors();
    void addTimer(int milliseconds, std::function<void()> function);
    void showDialog(detail::FileDialog kind, std::vector<FileFilter> filters, std::string name, std::function<void(const std::string&)> done);
    void showDialog(detail::FileDialog kind, std::vector<FileFilter> filters, std::string name, std::function<void(const std::vector<std::string>&)> done);
    void showAsk(std::string text, std::vector<std::string> buttons, std::function<void(int)> done);
    void attach(NodePtr node);
    void setTitleBar(NodePtr bar);
    void setMenuBar(NodePtr bar);
    void setStatusBar(NodePtr bar);
    void showToast(std::string text, double milliseconds);
    bool checkStyle();
    void handle(const cx::gui::Event& e);
    bool aiming() const;
    void stopAiming();
    bool needsRedraw() const;
    void paint();
    bool closed() const;
    const detail::DrawList& drawList() const;
    bool animating() const;
    detail::Cursor cursor() const;
    void setClock(std::function<double()> milliseconds);
    detail::Node* lookup(const std::string& id, const char* need = nullptr, bool quiet = false);
    void problem(const std::string& message) const;
    void forget(const detail::Node* page);
    void resolveContexts();
    void runTimers();
    void useDefaultFont();
    void start();
    double waitTime() const;
    void tick();
    void tellClosed();
    bool requestClose(bool user = false);
    void finishAsks();
    void drop(const cx::gui::Event& e);
    bool mnemonicKey(const cx::gui::Event& e);
    void runPosts();
    void paintInspector();
    std::vector<const detail::Node*> pathAt(float x, float y);
    void layout();
    void setHover(detail::Node* node);
    void setFocus(detail::Node* node);
    void dropLostFocus();
    bool focusNext(bool backwards);
    bool switchTabs(bool backwards);
    bool syncDialogs();
    bool syncTabs(bool run_pending);
    void forgetInside(const std::function<bool(const detail::Node*)>& inside);
    detail::Node* findMenuShortcut(const cx::gui::Event& e);
    bool inDialog(const detail::Node* node) const;
    detail::Node* dialogOf(const detail::Node* node) const;
    detail::Node* floatOf(const detail::Node* node) const;
    bool wheelFloats(float x, float y, float amount);
    detail::Node* tipAt(float x, float y);
    detail::Node* contextAt(float x, float y);
    detail::Node* contextOf(const detail::Node* node);
    bool openContext(detail::Node* wrapper, float x, float y);
    detail::Node* openMenus() const;
    detail::Node* toastAt(float x, float y) const;
    void dropToasts();
    void placeToasts(const detail::TextStyle& base, const Size& view, float bottom);
    double toastWait() const;
    void aimTip(detail::Node* target);
    void dropTip(bool block);
    bool tipDue() const;
    void revealFocus();
    void updateCursor();
    bool changed() const;
    bool popupOpen() const;
    bool listOpen() const;
    void closePopups();
    void hover(float x, float y, bool moved);
    bool headsForSubmenu(float x, float y);
    detail::Node* pick(float x, float y);
    void activate(detail::Node* node, bool from_overlay);
    void open(detail::Node* node, bool from_overlay);
    Window::FramePart framePart(float x, float y);
    Window::FrameLook frameLook() const;

    Window& window_;
    Renderer& renderer_;
    NodePtr root_;
    NodePtr title_;
    NodePtr bar_;
    NodePtr status_;
    NodePtr toasts_;
    detail::DrawList list_;
    std::shared_ptr<Fonts> fonts_;
    std::shared_ptr<int> life_ = std::make_shared<int>(0);
    App* app_ = nullptr;
    std::function<void()> on_close_request_;
    bool asking_close_ = false;
    std::vector<std::unique_ptr<Ask>> asks_;
    std::function<void(const std::vector<std::string>&)> on_drop_;
    float press_x_ = 0;
    float press_y_ = 0;
    bool drag_armed_ = false;
    Poster mail_;
    bool inspect_ = false;
    bool inspect_key_ = false;
    bool alt_held_ = false;
    bool alt_tap_ = false;
    bool alt_mode_ = false;
    bool menu_keys_ = false;
    std::string open_title_;
    int open_width_ = 0;
    int open_height_ = 0;
    WindowOptions open_options_;
    std::function<void(Ui&)> open_build_;
    mutable std::vector<std::string> problems_;
    std::unordered_map<std::string, detail::Node*> ids_;
    std::vector<std::string> duplicate_ids_;
    std::uint64_t ids_version_ = 0;
    std::unordered_map<std::type_index, std::shared_ptr<void>> states_;
    bool close_told_ = false;
    double painted_ = 0;
    double aim_end_ = 0;
    detail::TextStyle style_;
    detail::Node* pressed_ = nullptr;
    detail::Node* hovered_ = nullptr;
    detail::Node* focused_ = nullptr;
    detail::Node* popup_ = nullptr;
    std::vector<detail::Node*> dialogs_;
    std::vector<detail::Node*> before_;
    std::vector<detail::Node*> all_dialogs_;
    std::vector<detail::Node*> floats_;
    std::vector<detail::Node*> float_before_;
    detail::Node* tip_ = nullptr;
    double tip_due_ = 0;
    bool tip_open_ = false;
    bool tip_blocked_ = false;
    detail::Rect text_area_;
    float mouse_x_ = 0;
    float mouse_y_ = 0;
    bool aiming_ = false;
    bool mouse_inside_ = false;
    detail::Cursor cursor_ = detail::Cursor::Default;
    detail::Animation animation_;
    std::function<double()> clock_;
    std::unique_ptr<detail::StyleSheet> sheet_;
    std::unique_ptr<detail::StyleWatch> watch_;
    std::vector<Timer> timers_;
    struct CursorWatch {
        std::shared_ptr<detail::Link> link;
        bool pages = false;
        std::size_t last = 0;
        int shown = -1;
        const detail::Node* shown_page = nullptr;
        std::function<void(int)> function;
    };
    std::vector<CursorWatch> cursor_watch_;
    std::vector<std::shared_ptr<detail::Link>> key_watch_;
    std::string style_error_;
    bool dirty_ = true;
    bool closed_ = false;
};

namespace detail {
struct UiAccess {
    static void handle(Ui& ui, const cx::gui::Event& e) { ui.handle(e); }
    static void dragOutHook(std::function<void(const std::vector<std::string>&)> hook);
    static void paint(Ui& ui) { ui.paint(); }
    static const DrawList& drawList(const Ui& ui) { return ui.drawList(); }
    static bool needsRedraw(const Ui& ui) { return ui.needsRedraw(); }
    static bool aiming(const Ui& ui) { return ui.aiming(); }
    static void stopAiming(Ui& ui) { ui.stopAiming(); }
    static bool closed(const Ui& ui) { return ui.closed(); }
    static bool animating(const Ui& ui) { return ui.animating(); }
    static Cursor cursor(const Ui& ui) { return ui.cursor(); }
    static void setClock(Ui& ui, std::function<double()> clock) { ui.setClock(std::move(clock)); }
    static bool checkStyle(Ui& ui) { return ui.checkStyle(); }
};
}  // namespace detail

}  // namespace cx::gui
