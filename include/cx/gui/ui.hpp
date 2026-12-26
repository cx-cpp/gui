#pragma once
#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "cx/gui/app.hpp"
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
void setEnabledWhen(Node& node, std::function<bool()> when);

template <class F>
inline constexpr bool is_condition = std::is_invocable_r_v<bool, std::remove_cvref_t<F>&> && !std::is_same_v<std::remove_cvref_t<F>, bool>;
}  // namespace detail

enum class Pane { None, First, Second };

class NodePtr : public std::unique_ptr<detail::Node> {
public:
    using std::unique_ptr<detail::Node>::unique_ptr;

    NodePtr&& icon(const std::string& source) &&;
    NodePtr&& style(const std::string& names) &&;
    NodePtr&& enabled(bool& flag) &&;
    NodePtr&& enabled(bool&& value) &&;
    template <class F>
        requires detail::is_condition<F>
    NodePtr&& enabled(F&& when) && {
        if (*this) detail::setEnabledWhen(**this, std::function<bool()>(std::forward<F>(when)));
        return std::move(*this);
    }
    NodePtr&& onClick(std::function<void()> callback) &&;
    NodePtr&& onChange(std::function<void()> callback) &&;
    NodePtr&& onSubmit(std::function<void()> callback) &&;
    NodePtr&& onOpen(std::function<void()> callback) &&;
    NodePtr&& id(const std::string& name) &&;
    NodePtr&& onDrop(std::function<void(const std::vector<std::string>&)> callback) &&;
    NodePtr&& shortcut(const std::string& keys) &&;
    NodePtr&& minSize(float first, float second) &&;
    NodePtr&& collapsible(Pane pane) &&;
    NodePtr&& collapsible(Pane pane, bool& collapsed) &&;
    NodePtr&& closable(std::function<void()> on_close) &&;
    NodePtr&& dirty(bool& flag) &&;
    template <class... Parts>
    NodePtr&& tooltip(Parts&&... parts) &&;
};

namespace detail {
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
};

std::shared_ptr<Link> linkTo(Node* node);
void setId(Node& node, const std::string& name);
std::shared_ptr<Link> linkNew(NodePtr node);
}  // namespace detail

class Widget {
public:
    Widget() = default;
    explicit Widget(NodePtr node) : link_(detail::linkNew(std::move(node))) {}
    explicit Widget(std::shared_ptr<detail::Link> link) : link_(std::move(link)) {}

    operator NodePtr() const { return link_ ? std::move(link_->pending) : NodePtr{}; }
    explicit operator bool() const { return link_ && link_->node; }
    static const char* kind() { return nullptr; }
    static bool accepts(const detail::Node&) { return true; }

protected:
    detail::Node* node() const { return link_ ? link_->node : nullptr; }
    NodePtr& pending() const {
        static NodePtr none;
        none.reset();
        return link_ ? link_->pending : none;
    }
    std::shared_ptr<detail::Link> link_;
};

template <class Self>
class Handle : public Widget {
public:
    using Widget::Widget;

    Self id(const std::string& name) const {
        if (detail::Node* n = this->node()) detail::setId(*n, name);
        return Self(this->link_);
    }
    Self style(const std::string& names) const { return apply([&](NodePtr& p) { std::move(p).style(names); }); }
    Self icon(const std::string& source) const { return apply([&](NodePtr& p) { std::move(p).icon(source); }); }
    Self enabled(bool& flag) const { return apply([&](NodePtr& p) { std::move(p).enabled(flag); }); }
    Self enabled(bool&& value) const { return apply([&](NodePtr& p) { std::move(p).enabled(std::move(value)); }); }
    Self onClick(std::function<void()> callback) const { return apply([&](NodePtr& p) { std::move(p).onClick(std::move(callback)); }); }
    Self onChange(std::function<void()> callback) const { return apply([&](NodePtr& p) { std::move(p).onChange(std::move(callback)); }); }
    Self onSubmit(std::function<void()> callback) const { return apply([&](NodePtr& p) { std::move(p).onSubmit(std::move(callback)); }); }
    Self onOpen(std::function<void()> callback) const { return apply([&](NodePtr& p) { std::move(p).onOpen(std::move(callback)); }); }
    Self onDrop(std::function<void(const std::vector<std::string>&)> callback) const { return apply([&](NodePtr& p) { std::move(p).onDrop(std::move(callback)); }); }
    Self shortcut(const std::string& keys) const { return apply([&](NodePtr& p) { std::move(p).shortcut(keys); }); }
    template <class... Parts>
    Self tooltip(Parts&&... parts) const {
        return apply([&](NodePtr& p) { std::move(p).tooltip(std::forward<Parts>(parts)...); });
    }

private:
    template <class F>
    Self apply(F&& change) const {
        NodePtr& p = this->pending();
        if (p) change(p);
        return Self(this->link_);
    }
};

class Input : public Handle<Input> {
public:
    using Handle::Handle;
    std::string text() const;
    void setText(std::string text) const;
    static const char* kind() { return "input"; }
    static bool accepts(const detail::Node& node);
};

class TextArea : public Handle<TextArea> {
public:
    using Handle::Handle;
    std::string text() const;
    void setText(std::string text) const;
    static const char* kind() { return "textarea"; }
    static bool accepts(const detail::Node& node);
};

class Check : public Handle<Check> {
public:
    using Handle::Handle;
    bool checked() const;
    void setChecked(bool checked) const;
    static const char* kind() { return "checkbox, check or toggle"; }
    static bool accepts(const detail::Node& node);
};

class Combo : public Handle<Combo> {
public:
    using Handle::Handle;
    int index() const;
    void setIndex(int index) const;
    static const char* kind() { return "combo"; }
    static bool accepts(const detail::Node& node);
};

class List : public Handle<List> {
public:
    using Handle::Handle;
    int index() const;
    void setIndex(int index) const;
    static const char* kind() { return "list"; }
    static bool accepts(const detail::Node& node);
};

class Slider : public Handle<Slider> {
public:
    using Handle::Handle;
    double value() const;
    void setValue(double value) const;
    static const char* kind() { return "slider"; }
    static bool accepts(const detail::Node& node);
};

class Spin : public Handle<Spin> {
public:
    using Handle::Handle;
    double value() const;
    void setValue(double value) const;
    static const char* kind() { return "spin"; }
    static bool accepts(const detail::Node& node);
};

class TabBar : public Handle<TabBar> {
public:
    using Handle::Handle;
    void add(std::string text) const;
    void remove(int index) const;
    int index() const;
    void setIndex(int index) const;
    int size() const;
    std::string text(int index) const;
    void setText(int index, std::string text) const;
    void setDirty(int index, bool dirty) const;
    TabBar pages(const std::string& name) const;
    static const char* kind() { return "tabbar"; }
    static bool accepts(const detail::Node& node);
};

namespace detail {
Node* pageAt(Node* pages, int index, const char* kind, bool (*accepts)(const Node&));
int pageIndex(Node* pages);
int pageCount(Node* pages);
}  // namespace detail

class Pages : public Handle<Pages> {
public:
    using Handle::Handle;
    template <class T = Widget>
    T current() const {
        return at<T>(detail::pageIndex(node()));
    }
    template <class T = Widget>
    T at(int index) const {
        return T(detail::linkTo(detail::pageAt(node(), index, T::kind(), &T::accepts)));
    }
    int size() const { return detail::pageCount(node()); }
    static const char* kind() { return "pages"; }
    static bool accepts(const detail::Node& node);
};

class Component {
public:
    Component(std::function<NodePtr()> make, std::function<void(Ui&)> behave = nullptr);
    void attach(Ui& ui) const;

private:
    std::function<NodePtr()> make_;
    std::function<void(Ui&)> behave_;
};

namespace detail {
template <class T>
inline constexpr bool is_widget = std::is_same_v<std::remove_cvref_t<T>, NodePtr> || std::is_base_of_v<Widget, std::remove_cvref_t<T>>;
}  // namespace detail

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
    Key mnemonic = Key::None;
    std::string id;
    Values values;
    std::shared_ptr<void> own;
    std::weak_ptr<Link> link;
    bool shown_enabled = true;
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
    virtual void addOnClick(std::function<void()> callback);
    virtual void addOnChange(std::function<void()> callback);
    virtual void addOnSubmit(std::function<void()> callback);
    virtual void addOnOpen(std::function<void()> callback);
    virtual bool addOnPick(std::function<void(const std::string&)> callback);
    virtual bool addOnTabClose(std::function<void(int)> callback);
    virtual void setShortcut(const std::string& keys);
    virtual std::string shortcutError() const;
    static void chain(std::function<void()>& slot, std::function<void()> callback);
};

}  // namespace detail

namespace detail {
class StyleSheet;
struct StyleWatch;
}  // namespace detail

NodePtr column(std::vector<NodePtr> children);
NodePtr row(std::vector<NodePtr> children);

namespace detail {
NodePtr makeColumn();
NodePtr makeRow();
void addChild(Node& parent, NodePtr child);
}  // namespace detail
NodePtr checkbox(std::string label, bool& value);
NodePtr radio(std::string label, int& value, int number, std::function<void()> on_change = nullptr);
NodePtr radio(int& value, int number, NodePtr content, std::function<void()> on_change = nullptr);
NodePtr toggle(std::string label, bool& value, std::function<void()> on_change = nullptr);
NodePtr toggle(NodePtr icon, std::string label, bool& value, std::function<void()> on_change = nullptr);
NodePtr icon(const std::string& source);
NodePtr hsplit(NodePtr first, NodePtr second);
NodePtr hsplit(NodePtr first, NodePtr second, float& ratio);
NodePtr vsplit(NodePtr first, NodePtr second);
NodePtr vsplit(NodePtr first, NodePtr second, float& ratio);
NodePtr input(std::string hint, std::string& value, std::function<void()> on_enter = nullptr);
NodePtr textarea(std::string hint, std::string& value, int lines = 4, std::function<void()> on_change = nullptr);
Input input(std::string hint);
TextArea textarea(std::string hint, int lines = 4);
Check checkbox(std::string label);
Check toggle(std::string label);
Combo combo(std::vector<std::string> list, int index = 0, std::function<void()> on_change = nullptr);
List list(std::vector<std::string> items, int rows = 6, std::function<void()> on_change = nullptr, std::function<void()> on_open = nullptr);
TabBar tabbar(std::vector<std::string> tabs);
Pages pages(std::function<NodePtr()> make);

namespace detail {
Check ownedCheckbox(std::string label, bool checked);
Check ownedToggle(std::string label, bool checked, std::function<void()> on_change);
Check ownedCheck(std::string label, std::string shortcut, bool checked);
Slider ownedSlider(double min, double max, double value, bool integral, std::function<void()> on_change);
Spin ownedSpin(double min, double max, double value, double step, bool integral, std::function<void()> on_change);
}  // namespace detail

template <class B>
    requires std::is_same_v<std::remove_cvref_t<B>, bool> && (!std::is_lvalue_reference_v<B> || std::is_const_v<std::remove_reference_t<B>>)
Check checkbox(std::string label, B&& checked) {
    return detail::ownedCheckbox(std::move(label), checked);
}

template <class B>
    requires std::is_same_v<std::remove_cvref_t<B>, bool> && (!std::is_lvalue_reference_v<B> || std::is_const_v<std::remove_reference_t<B>>)
Check toggle(std::string label, B&& checked, std::function<void()> on_change = nullptr) {
    return detail::ownedToggle(std::move(label), checked, std::move(on_change));
}

template <class B>
    requires std::is_same_v<std::remove_cvref_t<B>, bool> && (!std::is_lvalue_reference_v<B> || std::is_const_v<std::remove_reference_t<B>>)
Check check(std::string label, B&& checked) {
    return detail::ownedCheck(std::move(label), std::string(), checked);
}

template <class B>
    requires std::is_same_v<std::remove_cvref_t<B>, bool> && (!std::is_lvalue_reference_v<B> || std::is_const_v<std::remove_reference_t<B>>)
Check check(std::string label, std::string shortcut, B&& checked) {
    return detail::ownedCheck(std::move(label), std::move(shortcut), checked);
}
NodePtr combo(int& selected, std::vector<std::string>& list, std::function<void()> on_change = nullptr);
NodePtr combo(int& selected, const std::vector<std::string>& list, std::function<void()> on_change = nullptr);
NodePtr combo(int& selected, std::vector<std::string>&& list, std::function<void()> on_change = nullptr);
NodePtr list(int& selected, std::vector<std::string>& items, int rows = 6, std::function<void()> on_change = nullptr, std::function<void()> on_open = nullptr);
NodePtr list(int& selected, const std::vector<std::string>& items, int rows = 6, std::function<void()> on_change = nullptr, std::function<void()> on_open = nullptr);
NodePtr list(int& selected, std::vector<std::string>&& items, int rows = 6, std::function<void()> on_change = nullptr, std::function<void()> on_open = nullptr);
struct TreeNode {
    std::string text;
    std::vector<TreeNode> children;
    bool open = false;
    int id = -1;
    bool operator==(const TreeNode&) const = default;
};

NodePtr tree(int& selected, std::vector<TreeNode>& items, int rows = 8, std::function<void()> on_change = nullptr, std::function<void()> on_open = nullptr);
NodePtr tree(int& selected, const std::vector<TreeNode>& items, int rows = 8, std::function<void()> on_change = nullptr, std::function<void()> on_open = nullptr);
NodePtr tree(int& selected, std::vector<TreeNode>&& items, int rows = 8, std::function<void()> on_change = nullptr, std::function<void()> on_open = nullptr);
NodePtr table(int& selected, std::vector<std::string> columns, std::vector<std::vector<std::string>>& rows, int visible = 8, std::function<void()> on_change = nullptr, std::function<void()> on_open = nullptr);
NodePtr table(int& selected, std::vector<std::string> columns, const std::vector<std::vector<std::string>>& rows, int visible = 8, std::function<void()> on_change = nullptr, std::function<void()> on_open = nullptr);
NodePtr table(int& selected, std::vector<std::string> columns, std::vector<std::vector<std::string>>&& rows, int visible = 8, std::function<void()> on_change = nullptr, std::function<void()> on_open = nullptr);
NodePtr scroll(float height, NodePtr content);
NodePtr image(const std::string& path);
NodePtr image(std::string& path);

namespace detail {
NodePtr makeSlider(std::function<double()> get, std::function<void(double)> set, std::function<double()> min, std::function<double()> max, double step, std::function<void()> on_change);
NodePtr makeProgress(std::function<double()> get, std::function<double()> min, std::function<double()> max);

template <class T>
inline constexpr bool is_number = std::is_arithmetic_v<std::remove_cvref_t<T>> && !std::is_same_v<std::remove_cvref_t<T>, bool>;

template <class T>
std::function<double()> numberPart(T&& number) {
    static_assert(is_number<T>, "slider() and progress() take numbers");
    if constexpr (std::is_lvalue_reference_v<T>)
        return [&number] { return static_cast<double>(number); };
    else
        return [number] { return static_cast<double>(number); };
}
}  // namespace detail

template <class T, class Min, class Max>
NodePtr slider(T& value, Min&& min, Max&& max, std::function<void()> on_change = nullptr) {
    static_assert(detail::is_number<T> && !std::is_const_v<T>, "slider() changes a number variable");
    auto set = [&value](double next) {
        if constexpr (std::is_integral_v<T>)
            value = static_cast<T>(next < 0 ? next - 0.5 : next + 0.5);
        else
            value = static_cast<T>(next);
    };
    return detail::makeSlider(detail::numberPart(value), set, detail::numberPart(std::forward<Min>(min)), detail::numberPart(std::forward<Max>(max)), std::is_integral_v<T> ? 1 : 0, std::move(on_change));
}

namespace detail {
NodePtr makeSpin(std::function<double()> get, std::function<void(double)> set, std::function<double()> min, std::function<double()> max, double step, bool integral, std::function<void()> on_change);
}  // namespace detail

template <class T, class Min, class Max, class Step>
    requires detail::is_number<Step>
NodePtr spin(T& value, Min&& min, Max&& max, Step step, std::function<void()> on_change = nullptr) {
    static_assert(detail::is_number<T> && !std::is_const_v<T>, "spin() changes a number variable");
    auto set = [&value](double next) { value = static_cast<T>(next); };
    return detail::makeSpin(detail::numberPart(value), set, detail::numberPart(std::forward<Min>(min)), detail::numberPart(std::forward<Max>(max)), static_cast<double>(step), std::is_integral_v<T>, std::move(on_change));
}

template <class T, class Min, class Max>
NodePtr spin(T& value, Min&& min, Max&& max, std::function<void()> on_change = nullptr) {
    return spin(value, std::forward<Min>(min), std::forward<Max>(max), 1, std::move(on_change));
}

namespace detail {
template <class Min, class Max, class Value>
inline constexpr bool owned_numbers = is_number<Min> && is_number<Max> && is_number<Value> && !std::is_lvalue_reference_v<Min>;

template <class Min, class Max, class Value>
inline constexpr bool all_integral = std::is_integral_v<std::remove_cvref_t<Min>> && std::is_integral_v<std::remove_cvref_t<Max>> && std::is_integral_v<std::remove_cvref_t<Value>>;
}  // namespace detail

template <class Min, class Max, class Value>
    requires detail::owned_numbers<Min, Max, Value>
Slider slider(Min&& min, Max&& max, Value&& value, std::function<void()> on_change = nullptr) {
    return detail::ownedSlider(static_cast<double>(min), static_cast<double>(max), static_cast<double>(value), detail::all_integral<Min, Max, Value>, std::move(on_change));
}

template <class Min, class Max, class Value, class Step>
    requires(detail::owned_numbers<Min, Max, Value> && detail::is_number<Step>)
Spin spin(Min&& min, Max&& max, Value&& value, Step step, std::function<void()> on_change = nullptr) {
    return detail::ownedSpin(static_cast<double>(min), static_cast<double>(max), static_cast<double>(value), static_cast<double>(step), detail::all_integral<Min, Max, Value>, std::move(on_change));
}

template <class Min, class Max, class Value>
    requires detail::owned_numbers<Min, Max, Value>
Spin spin(Min&& min, Max&& max, Value&& value, std::function<void()> on_change = nullptr) {
    return spin(std::forward<Min>(min), std::forward<Max>(max), std::forward<Value>(value), 1, std::move(on_change));
}

template <class T, class Min, class Max>
NodePtr progress(T& value, Min&& min, Max&& max) {
    return detail::makeProgress(detail::numberPart(value), detail::numberPart(std::forward<Min>(min)), detail::numberPart(std::forward<Max>(max)));
}

using LabelPart = std::function<std::string()>;

namespace detail {
NodePtr makeLabel(std::vector<LabelPart> parts);
std::string formatNumber(double value);

template <class T>
std::string toText(const T& value) {
    if constexpr (std::is_same_v<T, bool>)
        return value ? "true" : "false";
    else if constexpr (std::is_same_v<T, char>)
        return std::string(1, value);
    else if constexpr (std::is_floating_point_v<T>)
        return formatNumber(static_cast<double>(value));
    else if constexpr (std::is_integral_v<T>)
        return std::to_string(value);
    else {
        static_assert(std::is_convertible_v<const T&, std::string_view>, "label() takes strings, numbers and bool");
        return std::string(std::string_view(value));
    }
}

template <class T>
LabelPart labelPart(T&& part) {
    using Value = std::remove_cvref_t<T>;
    if constexpr (std::is_same_v<Value, LabelPart>)
        return std::forward<T>(part);
    else if constexpr (std::is_array_v<Value> || std::is_pointer_v<Value>)
        return [text = toText<std::string_view>(part)] { return text; };
    else if constexpr (std::is_lvalue_reference_v<T>)
        return [&part] { return toText<Value>(part); };
    else
        return [text = toText<Value>(part)] { return text; };
}
}  // namespace detail

template <class... Parts>
NodePtr label(Parts&&... parts) {
    std::vector<LabelPart> list;
    list.reserve(sizeof...(parts));
    (list.push_back(detail::labelPart(std::forward<Parts>(parts))), ...);
    return detail::makeLabel(std::move(list));
}

template <class Yes, class No>
LabelPart pick(const bool& flag, Yes&& yes, No&& no) {
    return [&flag, yes = detail::labelPart(std::forward<Yes>(yes)), no = detail::labelPart(std::forward<No>(no))] { return flag ? yes() : no(); };
}

template <class Yes, class No>
LabelPart pick(const bool&& flag, Yes&& yes, No&& no) = delete;

namespace detail {
template <class... Args>
inline constexpr bool leadsWithIcon = sizeof...(Args) >= 1 && std::is_same_v<std::remove_cvref_t<std::tuple_element_t<0, std::tuple<Args...>>>, NodePtr>;

NodePtr makeButton(std::vector<LabelPart> parts, std::function<void()> on_click);
NodePtr makeButton(NodePtr icon, std::vector<LabelPart> parts, std::function<void()> on_click);
}  // namespace detail

namespace detail {
template <class... Args>
inline constexpr bool endsWithCallback = sizeof...(Args) >= 2 && std::is_constructible_v<std::function<void()>, std::tuple_element_t<sizeof...(Args) - 1, std::tuple<Args...>>> &&
                                         !std::is_same_v<std::remove_cvref_t<std::tuple_element_t<sizeof...(Args) - 1, std::tuple<Args...>>>, LabelPart>;
}  // namespace detail

namespace detail {
template <class T>
inline constexpr bool is_label_arg = std::is_same_v<std::remove_cvref_t<T>, LabelPart> || std::is_arithmetic_v<std::remove_cvref_t<T>> || std::is_convertible_v<const std::remove_cvref_t<T>&, std::string_view>;

template <class First, class... Rest>
inline constexpr bool is_button_text = (std::is_same_v<std::remove_cvref_t<First>, NodePtr> || is_label_arg<First>) && (is_label_arg<Rest> && ...);
}  // namespace detail

template <class... Args>
    requires(sizeof...(Args) >= 1 && !detail::endsWithCallback<Args...> && detail::is_button_text<Args...>)
NodePtr button(Args&&... args) {
    constexpr std::size_t count = sizeof...(Args);
    constexpr std::size_t first = detail::leadsWithIcon<Args...> ? 1 : 0;
    auto all = std::forward_as_tuple(std::forward<Args>(args)...);
    std::vector<LabelPart> list;
    list.reserve(count - first);
    [&]<std::size_t... I>(std::index_sequence<I...>) { (list.push_back(detail::labelPart(std::get<I + first>(std::move(all)))), ...); }(std::make_index_sequence<count - first>{});
    NodePtr lead;
    if constexpr (first == 1) lead = std::move(std::get<0>(all));
    return detail::makeButton(std::move(lead), std::move(list), nullptr);
}

template <class... Args>
    requires detail::endsWithCallback<Args...>
NodePtr button(Args&&... args) {
    constexpr std::size_t count = sizeof...(Args) - 1;
    constexpr std::size_t first = detail::leadsWithIcon<Args...> ? 1 : 0;
    auto all = std::forward_as_tuple(std::forward<Args>(args)...);
    std::vector<LabelPart> list;
    list.reserve(count - first);
    [&]<std::size_t... I>(std::index_sequence<I...>) { (list.push_back(detail::labelPart(std::get<I + first>(std::move(all)))), ...); }(std::make_index_sequence<count - first>{});
    NodePtr lead;
    if constexpr (first == 1) lead = std::move(std::get<0>(all));
    return detail::makeButton(std::move(lead), std::move(list), std::function<void()>(std::get<count>(std::move(all))));
}

namespace detail {
NodePtr makeTab(std::vector<LabelPart> parts, NodePtr content);
NodePtr makeTab(NodePtr icon, std::vector<LabelPart> parts, NodePtr content);
NodePtr makeTabs(int& value, std::vector<NodePtr> pages, std::function<void()> on_change);

struct TabSource {
    std::function<std::size_t()> size;
    std::function<const void*()> data;
    std::function<NodePtr(std::size_t)> make;
};

NodePtr makeTabs(int& value, TabSource source, std::function<void()> on_change);
NodePtr makeTabBar(int& value, TabSource source, std::function<void()> on_change);
NodePtr makePages(int& value, std::vector<NodePtr> pages);
NodePtr makePages(int& value, TabSource source);
}  // namespace detail

template <class... Args>
    requires(sizeof...(Args) >= 1 && detail::is_widget<std::tuple_element_t<sizeof...(Args) - 1, std::tuple<Args...>>>)
NodePtr tab(Args&&... args) {
    constexpr std::size_t count = sizeof...(Args) - 1;
    constexpr std::size_t first = count >= 1 && detail::leadsWithIcon<Args...> ? 1 : 0;
    auto all = std::forward_as_tuple(std::forward<Args>(args)...);
    std::vector<LabelPart> list;
    list.reserve(count - first);
    [&]<std::size_t... I>(std::index_sequence<I...>) { (list.push_back(detail::labelPart(std::get<I + first>(std::move(all)))), ...); }(std::make_index_sequence<count - first>{});
    NodePtr lead;
    if constexpr (first == 1) lead = std::move(std::get<0>(all));
    return detail::makeTab(std::move(lead), std::move(list), NodePtr(std::move(std::get<count>(all))));
}

template <class... Args>
    requires(sizeof...(Args) >= 1 && !detail::is_widget<std::tuple_element_t<sizeof...(Args) - 1, std::tuple<Args...>>> && detail::is_button_text<Args...>)
NodePtr tab(Args&&... args) {
    constexpr std::size_t count = sizeof...(Args);
    constexpr std::size_t first = detail::leadsWithIcon<Args...> ? 1 : 0;
    auto all = std::forward_as_tuple(std::forward<Args>(args)...);
    std::vector<LabelPart> list;
    list.reserve(count - first);
    [&]<std::size_t... I>(std::index_sequence<I...>) { (list.push_back(detail::labelPart(std::get<I + first>(std::move(all)))), ...); }(std::make_index_sequence<count - first>{});
    NodePtr lead;
    if constexpr (first == 1) lead = std::move(std::get<0>(all));
    return detail::makeTab(std::move(lead), std::move(list), nullptr);
}

template <class... Args>
    requires(sizeof...(Args) >= 1 && std::is_same_v<std::remove_cvref_t<std::tuple_element_t<0, std::tuple<Args...>>>, NodePtr>)
NodePtr tabs(int& value, Args&&... args) {
    using Last = std::remove_cvref_t<std::tuple_element_t<sizeof...(Args) - 1, std::tuple<Args...>>>;
    constexpr bool callback = !std::is_same_v<Last, NodePtr>;
    constexpr std::size_t count = sizeof...(Args) - (callback ? 1 : 0);
    auto all = std::forward_as_tuple(std::forward<Args>(args)...);
    std::vector<NodePtr> pages;
    pages.reserve(count);
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        static_assert((std::is_same_v<std::remove_cvref_t<std::tuple_element_t<I, std::tuple<Args...>>>, NodePtr> && ...), "tabs() takes tab() widgets and an optional function");
        (pages.push_back(std::move(std::get<I>(all))), ...);
    }(std::make_index_sequence<count>{});
    std::function<void()> on_change;
    if constexpr (callback) on_change = std::function<void()>(std::get<count>(std::move(all)));
    return detail::makeTabs(value, std::move(pages), std::move(on_change));
}

template <class T, class Make>
    requires std::is_convertible_v<std::invoke_result_t<Make&, T&>, NodePtr>
NodePtr tabs(int& value, std::vector<T>& items, Make make, std::function<void()> on_change = {}) {
    detail::TabSource source;
    source.size = [&items] { return items.size(); };
    source.data = [&items] { return static_cast<const void*>(items.data()); };
    source.make = [&items, make = std::move(make)](std::size_t i) mutable -> NodePtr { return make(items[i]); };
    return detail::makeTabs(value, std::move(source), std::move(on_change));
}

template <class T, class Make>
    requires std::is_convertible_v<std::invoke_result_t<Make&, T&>, NodePtr>
NodePtr tabbar(int& value, std::vector<T>& items, Make make, std::function<void()> on_change = {}) {
    detail::TabSource source;
    source.size = [&items] { return items.size(); };
    source.data = [&items] { return static_cast<const void*>(items.data()); };
    source.make = [&items, make = std::move(make)](std::size_t i) mutable -> NodePtr { return make(items[i]); };
    return detail::makeTabBar(value, std::move(source), std::move(on_change));
}

template <class... Pages>
    requires(sizeof...(Pages) >= 1 && (detail::is_widget<Pages> && ...))
NodePtr pages(int& value, Pages&&... list) {
    std::vector<NodePtr> all;
    all.reserve(sizeof...(Pages));
    (all.push_back(NodePtr(std::move(list))), ...);
    return detail::makePages(value, std::move(all));
}

template <class T, class Make>
    requires std::is_convertible_v<std::invoke_result_t<Make&, T&>, NodePtr>
NodePtr pages(int& value, std::vector<T>& items, Make make) {
    detail::TabSource source;
    source.size = [&items] { return items.size(); };
    source.data = [&items] { return static_cast<const void*>(items.data()); };
    source.make = [&items, make = std::move(make)](std::size_t i) mutable -> NodePtr { return make(items[i]); };
    return detail::makePages(value, std::move(source));
}

namespace detail {
NodePtr makeDialog(bool& open, std::vector<LabelPart> title, NodePtr content, std::function<void()> on_close);
}  // namespace detail

template <class... Args>
    requires(sizeof...(Args) >= 1)
NodePtr dialog(bool& open, Args&&... args) {
    constexpr std::size_t count = sizeof...(Args);
    using Last = std::remove_cvref_t<std::tuple_element_t<count - 1, std::tuple<Args...>>>;
    constexpr bool callback = !detail::is_widget<Last>;
    static_assert(!callback || count >= 2, "dialog() takes a title, a widget and an optional function");
    constexpr std::size_t body = callback ? (count >= 2 ? count - 2 : 0) : count - 1;
    static_assert(detail::is_widget<std::tuple_element_t<body, std::tuple<Args...>>>, "dialog() takes a title, a widget and an optional function");
    auto all = std::forward_as_tuple(std::forward<Args>(args)...);
    std::vector<LabelPart> title;
    title.reserve(body);
    [&]<std::size_t... I>(std::index_sequence<I...>) { (title.push_back(detail::labelPart(std::get<I>(std::move(all)))), ...); }(std::make_index_sequence<body>{});
    std::function<void()> on_close;
    if constexpr (callback) on_close = std::function<void()>(std::get<count - 1>(std::move(all)));
    return detail::makeDialog(open, std::move(title), NodePtr(std::move(std::get<body>(all))), std::move(on_close));
}

namespace detail {
NodePtr makeTooltip(std::vector<LabelPart> text, NodePtr widget);
}  // namespace detail

template <class... Args>
    requires(sizeof...(Args) >= 1 && detail::is_widget<std::tuple_element_t<sizeof...(Args) - 1, std::tuple<Args...>>>)
NodePtr tooltip(Args&&... args) {
    constexpr std::size_t count = sizeof...(Args) - 1;
    auto all = std::forward_as_tuple(std::forward<Args>(args)...);
    std::vector<LabelPart> list;
    list.reserve(count);
    [&]<std::size_t... I>(std::index_sequence<I...>) { (list.push_back(detail::labelPart(std::get<I>(std::move(all)))), ...); }(std::make_index_sequence<count>{});
    return detail::makeTooltip(std::move(list), NodePtr(std::move(std::get<count>(all))));
}

template <class... Parts>
NodePtr&& NodePtr::tooltip(Parts&&... parts) && {
    std::vector<LabelPart> list;
    list.reserve(sizeof...(parts));
    (list.push_back(detail::labelPart(std::forward<Parts>(parts))), ...);
    *this = detail::makeTooltip(std::move(list), std::move(*this));
    return std::move(*this);
}

namespace detail {
NodePtr makeCollapse(std::vector<LabelPart> title, NodePtr content, bool* open);
NodePtr makeCollapse(NodePtr icon, std::vector<LabelPart> title, NodePtr content, bool* open);
}  // namespace detail

template <class... Args>
    requires(sizeof...(Args) >= 1)
NodePtr collapse(Args&&... args) {
    using Last = std::tuple_element_t<sizeof...(Args) - 1, std::tuple<Args...>>;
    constexpr bool bound = std::is_same_v<Last, bool&>;
    constexpr std::size_t body = sizeof...(Args) - (bound ? 2 : 1);
    static_assert(detail::is_widget<std::tuple_element_t<body, std::tuple<Args...>>>, "collapse() takes a title, a widget and an optional bool");
    constexpr std::size_t first = body >= 1 && detail::leadsWithIcon<Args...> ? 1 : 0;
    auto all = std::forward_as_tuple(std::forward<Args>(args)...);
    std::vector<LabelPart> list;
    list.reserve(body - first);
    [&]<std::size_t... I>(std::index_sequence<I...>) { (list.push_back(detail::labelPart(std::get<I + first>(std::move(all)))), ...); }(std::make_index_sequence<body - first>{});
    bool* open = nullptr;
    if constexpr (bound) open = &std::get<sizeof...(Args) - 1>(all);
    NodePtr lead;
    if constexpr (first == 1) lead = std::move(std::get<0>(all));
    return detail::makeCollapse(std::move(lead), std::move(list), NodePtr(std::move(std::get<body>(all))), open);
}

namespace detail {
NodePtr makeStatusBar();
}  // namespace detail

template <class... Args>
NodePtr statusbar(Args&&... args) {
    NodePtr node = detail::makeStatusBar();
    std::vector<LabelPart> text;
    auto flush = [&] {
        if (!text.empty()) detail::addChild(*node, detail::makeLabel(std::move(text)));
        text.clear();
    };
    auto add = [&]<class A>(A&& arg) {
        if constexpr (detail::is_widget<A>) {
            flush();
            detail::addChild(*node, NodePtr(std::move(arg)));
        } else {
            text.push_back(detail::labelPart(std::forward<A>(arg)));
        }
    };
    (add(std::forward<Args>(args)), ...);
    flush();
    return node;
}

namespace detail {
NodePtr makeTitleBar();
NodePtr makeMenuBar();
NodePtr makeMenu(std::string title);
}  // namespace detail
NodePtr separator();
NodePtr spacer();
NodePtr item(std::string label, std::string shortcut, std::function<void()> on_click);
NodePtr item(std::string label, std::function<void()> on_click);
NodePtr item(NodePtr icon, std::string label, std::string shortcut, std::function<void()> on_click);
NodePtr item(NodePtr icon, std::string label, std::function<void()> on_click);
NodePtr item(std::string label);

template <class S>
    requires(std::is_convertible_v<S, std::string_view> && !std::is_null_pointer_v<std::remove_cvref_t<S>>)
NodePtr item(std::string label, S&& shortcut) {
    return item(std::move(label), std::string(std::string_view(shortcut)), nullptr);
}
NodePtr check(std::string label, bool& value);
NodePtr check(std::string label, std::string shortcut, bool& value);
NodePtr items(std::vector<std::string>& list, std::function<void(const std::string&)> on_click);
NodePtr items(std::vector<std::string>& list);
NodePtr enabled(bool& flag, NodePtr widget);
NodePtr enabled(bool&& value, NodePtr widget);

template <class F>
    requires detail::is_condition<F>
NodePtr enabled(F&& when, NodePtr widget) {
    if (widget) detail::setEnabledWhen(*widget, std::function<bool()>(std::forward<F>(when)));
    return widget;
}
NodePtr style(const std::string& names, NodePtr widget);

template <class... Children>
NodePtr column(Children... children) {
    static_assert((detail::is_widget<Children> && ...), "column() takes widgets");
    NodePtr node = detail::makeColumn();
    (detail::addChild(*node, NodePtr(std::move(children))), ...);
    return node;
}

template <class... Children>
NodePtr row(Children... children) {
    static_assert((detail::is_widget<Children> && ...), "row() takes widgets");
    NodePtr node = detail::makeRow();
    (detail::addChild(*node, NodePtr(std::move(children))), ...);
    return node;
}

template <class... Children>
NodePtr titleBar(Children... children) {
    static_assert((detail::is_widget<Children> && ...), "titleBar() takes widgets");
    NodePtr node = detail::makeTitleBar();
    (detail::addChild(*node, NodePtr(std::move(children))), ...);
    return node;
}

template <class... Menus>
NodePtr menuBar(Menus... menus) {
    static_assert((detail::is_widget<Menus> && ...), "menuBar() takes widgets");
    NodePtr node = detail::makeMenuBar();
    (detail::addChild(*node, NodePtr(std::move(menus))), ...);
    return node;
}

template <class... Entries>
NodePtr menu(std::string title, Entries... entries) {
    static_assert((detail::is_widget<Entries> && ...), "menu() takes items");
    NodePtr node = detail::makeMenu(std::move(title));
    (detail::addChild(*node, NodePtr(std::move(entries))), ...);
    return node;
}

namespace detail {
NodePtr makeContextMenu(NodePtr widget, std::vector<NodePtr> entries);
}  // namespace detail

template <class... Entries>
NodePtr contextmenu(NodePtr widget, Entries... entries) {
    static_assert((detail::is_widget<Entries> && ...), "contextmenu() takes a widget and items");
    std::vector<NodePtr> list;
    (list.push_back(NodePtr(std::move(entries))), ...);
    return detail::makeContextMenu(std::move(widget), std::move(list));
}

namespace detail {
template <class T>
inline constexpr bool is_duration = false;

template <class R, class P>
inline constexpr bool is_duration<std::chrono::duration<R, P>> = true;
}  // namespace detail

class Poster {
public:
    bool operator()(std::function<void()> function) const;
    explicit operator bool() const;

private:
    friend class Ui;
    struct Mailbox;
    std::shared_ptr<Mailbox> box_;
};

class Ui {
public:
    Ui(Window& window, Renderer& renderer);
    ~Ui();
    Ui(const Ui&) = delete;
    Ui& operator=(const Ui&) = delete;

    void setFont(const Font& font, int size = 16);
    void setBoldFont(const Font& font);
    void add(NodePtr node);
    void setTitleBar(NodePtr bar);
    void setMenuBar(NodePtr bar);
    void setStatusBar(NodePtr bar);
    void showToast(std::string text, double milliseconds = 3000);
    void openFile(std::function<void(const std::string&)> done);
    void openFile(std::vector<FileFilter> filters, std::function<void(const std::string&)> done);
    void openFiles(std::function<void(const std::vector<std::string>&)> done);
    void openFiles(std::vector<FileFilter> filters, std::function<void(const std::vector<std::string>&)> done);
    void saveFile(std::function<void(const std::string&)> done);
    void saveFile(std::string name, std::function<void(const std::string&)> done);
    void saveFile(std::vector<FileFilter> filters, std::string name, std::function<void(const std::string&)> done);
    void openFolder(std::function<void(const std::string&)> done);

    template <class... Args>
        requires(sizeof...(Args) >= 1)
    void toast(Args&&... args) {
        using Last = std::remove_cvref_t<std::tuple_element_t<sizeof...(Args) - 1, std::tuple<Args...>>>;
        constexpr bool timed = detail::is_duration<Last>;
        constexpr std::size_t count = sizeof...(Args) - (timed ? 1 : 0);
        auto all = std::forward_as_tuple(std::forward<Args>(args)...);
        std::string text;
        [&]<std::size_t... I>(std::index_sequence<I...>) { ((text += detail::labelPart(std::get<I>(std::move(all)))()), ...); }(std::make_index_sequence<count>{});
        double milliseconds = 3000;
        if constexpr (timed) milliseconds = std::chrono::duration<double, std::milli>(std::get<count>(all)).count();
        showToast(std::move(text), milliseconds);
    }
    bool setStyle(const std::string& css);
    bool loadStyle(const std::string& path);
    bool watchStyle(const std::string& path);
    bool checkStyle();
    const std::string& styleError() const;
    const std::string& iconError() const;
    const std::string& shortcutError() const;
    void every(int milliseconds, std::function<void()> function);
    void run();

    void handle(const Event& e);
    bool aiming() const;
    void stopAiming();
    bool needsRedraw() const;
    void paint();
    bool closed() const;
    void close();
    void onClose(std::function<void()> function);
    void onCloseRequest(std::function<bool()> function);
    void post(std::function<void()> function);
    Poster poster() const;
    void inspect(bool on);
    void onDrop(std::function<void(const std::vector<std::string>&)> function);
    std::string clipboard() const;
    void setClipboard(const std::string& text);
    std::string windowState() const;
    bool restoreWindowState(const std::string& state);
    template <class T = Widget>
    T find(const std::string& name) {
        return T(detail::linkTo(findId(name, T::kind(), &T::accepts)));
    }
    void on(const std::string& name, std::function<void()> function);
    void on(const std::string& name, const std::string& event, std::function<void()> function);
    void on(const std::string& name, std::function<void(const std::string&)> function);
    void on(const std::string& name, const std::string& event, std::function<void(int)> function);
    const std::string& idError() const;
    App& app() const;
    bool openNew();
    void ask(std::string text, std::vector<std::string> buttons, std::function<void(int picked)> done = nullptr);
    const detail::DrawList& drawList() const;
    bool animating() const;
    detail::Cursor cursor() const;
    void setClock(std::function<double()> milliseconds);

private:
    friend class App;
    friend class Window;
    friend struct FrameProbe;
    struct Fonts;
    struct Ask;
    struct Timer {
        double interval = 0;
        double next = 0;
        std::function<void()> function;
    };
    void runTimers();
    void useDefaultFont();
    void start();
    double waitTime() const;
    void tick();
    void tellClosed();
    bool requestClose(bool user = false);
    void finishAsks();
    void drop(const Event& e);
    bool mnemonicKey(const Event& e);
    detail::Node* findId(const std::string& name, const char* kind, bool (*accepts)(const detail::Node&));
    void idProblem(const std::string& message);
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
    void linkPages();
    bool syncPages();
    void forgetInside(const std::function<bool(const detail::Node*)>& inside);
    detail::Node* findMenuShortcut(const Event& e);
    bool inDialog(const detail::Node* node) const;
    detail::Node* dialogOf(const detail::Node* node) const;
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
    std::function<void()> on_close_;
    std::function<bool()> on_close_request_;
    bool asking_close_ = false;
    std::vector<std::unique_ptr<Ask>> asks_;
    std::function<void(const std::vector<std::string>&)> on_drop_;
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
    mutable std::string id_error_;
    std::vector<std::string> id_problems_;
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
    std::string style_error_;
    mutable std::string icon_error_;
    mutable std::string shortcut_error_;
    bool dirty_ = true;
    bool closed_ = false;
};

}  // namespace cx::gui
