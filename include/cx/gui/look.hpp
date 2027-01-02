#pragma once
#include <optional>
#include <string>
#include <vector>

#include "cx/gui/cursor.hpp"
#include "cx/gui/draw.hpp"
#include "cx/gui/layout.hpp"

namespace cx::gui {

namespace detail {

enum class TextAlign { Left, Center, Right };

enum class MarkShape { None, Check, Dash, Dot, ChevronDown, ChevronRight, Triangle, Cross, ChevronUp, ChevronLeft };

struct Transition {
    std::string property;
    float duration = 0;
    float delay = 0;
    float curve[4] = {0.25f, 0.1f, 0.25f, 1};
};

struct ScrollColors {
    Color thumb;
    Color track;
};

struct Look {
    std::optional<Color> background;
    std::optional<Color> base_background;
    GradientPtr gradient;
    GradientPtr base_gradient;
    ImagePtr image;
    ImageFit image_fit;
    ImageFit object_fit{ImageSize::Fill, {}, {}, {50, Length::Unit::Percent}, {50, Length::Unit::Percent}, false, false};
    std::vector<Shadow> shadows;
    bool no_shadow = false;
    std::vector<Transition> transitions;
    std::optional<Cursor> cursor;
    std::optional<Color> accent;
    std::optional<ScrollColors> scrollbar;
    std::optional<Color> color;
    std::optional<Color> hint;
    std::optional<Color> border_color[4];
    Length border_width[4];
    Length radius[4];
    Length outline_width;
    std::optional<Color> outline_color;
    Length outline_offset;
    Length font_size;
    Length stroke_width;
    Length icon_size;
    std::optional<MarkShape> mark_shape;
    std::optional<float> show_delay;
    std::optional<TextAlign> align;
    std::optional<bool> bold;
    std::optional<bool> wrap;
    Length line_height;
    bool line_multiple = false;
    bool ellipsis = false;
    int tab_size = 0;
    float opacity = 1;
    bool background_state = false;
    bool color_state = false;
    char background_ref = 0;
    char base_background_ref = 0;
    char border_ref[4] = {0, 0, 0, 0};
    char outline_ref = 0;
    char color_ref = 0;
};

}  // namespace detail

}  // namespace cx::gui
