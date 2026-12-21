#pragma once
#include <deque>
#include <expected>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "types.h"

namespace cx::gui {

// Interaction states a widget can be in. Selectors use them as ":hover", ":active", ...
enum State : uint32_t {
    StateHover = 1,
    StateActive = 2,
    StateFocus = 4,
    StateDisabled = 8,
    StateChecked = 16,
};

// Every visual property of a widget lives here. Which ones a widget reads is documented
// in docs/STYLING.md; unused ones are simply ignored.
struct BoxStyle {
    Color background{0, 0, 0, 0};   // top of the vertical gradient
    Color background2{0, 0, 0, 0};  // bottom of the gradient (same as background = flat)
    Color border{0, 0, 0, 0};
    Color color{1, 1, 1, 1};        // text
    Color accent{0.36f, 0.55f, 1, 1};  // fills: slider, progress, caret
    Color mark{1, 1, 1, 1};         // glyphs: check mark, arrows
    Color selection{0.36f, 0.55f, 1, 0.35f};  // text selection highlight
    float border_width = 0;
    float radius = 0;
    float font_size = 14;
    float size = 16;                // checkbox box size
    float transition = 0.12f;       // seconds to animate between states
    float height = 0;               // 0 = automatic
    float spacing = 6;              // gap between items (window) / margin (separator)
    Vec2 padding{8, 4};
    Shadow shadow;
};

// Colours and numbers interpolate; discrete layout values are taken from `b`.
BoxStyle lerp(const BoxStyle& a, const BoxStyle& b, float t);

template <class T>
struct Opt {
    T value{};
    bool set = false;
    Opt& operator=(const T& v) { value = v; set = true; return *this; }
};

#define CX_GUI_COLOR_PROPS(X) X(background) X(background2) X(border) X(color) X(accent) X(mark) X(selection)
#define CX_GUI_FLOAT_PROPS(X) X(border_width) X(radius) X(font_size) X(size) X(transition) X(height) X(spacing)

// A partial style: only properties that were assigned are applied.
//   style.rule("button:hover").background = Color::hex(0xff0000);
struct StyleOverride {
#define X(n) Opt<Color> n;
    CX_GUI_COLOR_PROPS(X)
#undef X
#define X(n) Opt<float> n;
    CX_GUI_FLOAT_PROPS(X)
#undef X
    Opt<Vec2> padding;
    Opt<Shadow> shadow;

    StyleOverride& setBackground(Color c) { background = c; background2 = c; return *this; }
    StyleOverride& setGradient(Color top, Color bottom) { background = top; background2 = bottom; return *this; }
    void apply(BoxStyle& s) const;
};

class StyleSheet {
public:
    void clear();

    // CSS-like text. Later sources override earlier ones. Returns false if there were errors.
    bool addCss(std::string css);
    bool addFile(const std::string& path);
    // Re-reads files whose modification time changed (throttled). Returns true if reloaded.
    bool reloadIfChanged();

    // Override a CSS variable (e.g. "--accent") from code; wins over every source.
    void setVariable(const std::string& name, const std::string& value);
    // Sets --accent, --accent-hi, --accent-hi2, --accent-lo from one colour.
    void setAccent(Color base);

    // Programmatic rule, applied after all CSS. Selector: "button", "button.danger:hover", "*".
    StyleOverride& rule(std::string_view selector);

    // Final style of a widget type with optional space-separated classes in a given state.
    BoxStyle resolve(std::string_view widget, std::string_view classes, uint32_t states) const;

    const std::vector<std::string>& errors() const { return errors_; }

private:
    struct Rule {
        std::string widget = "*", cls;
        uint32_t states = 0;
        StyleOverride o;
        int specificity() const;
    };
    struct Source {
        std::string text, path;
        std::filesystem::file_time_type mtime{};
    };
    void rebuild();
    static std::expected<Rule, std::string> parseSelector(std::string_view sel);

    std::vector<Source> sources_;
    std::map<std::string, std::string> var_overrides_;
    std::vector<Rule> parsed_;
    std::deque<Rule> code_;
    std::vector<std::string> errors_;
    double last_check_ = 0;
};

namespace theme {
const std::string& dark();
const std::string& light();
}  // namespace theme

}  // namespace cx::gui
