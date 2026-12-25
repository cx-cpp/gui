#include "part.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

#include "icon.hpp"
#include "image.hpp"
#include "style.hpp"

namespace cx::gui {

using namespace detail;

namespace {

constexpr float kHuge = std::numeric_limits<float>::infinity();

}  // namespace

Part::Part(const char* name, bool shade, Kind kind) : shade_(shade), kind_(kind) { part_name = name; }

const char* Part::type() const { return kind_ == Kind::Bar ? "scrollbar" : ""; }

bool Part::shades() const { return shade_; }

std::optional<Color> Part::background(const TextStyle&) const {
    auto shade = [&](Color c, bool state) {
        if (!shade_ || state || disabled || c.a == 0) return c;
        return pressed ? pressShade(c) : hovered || open ? hoverShade(c) : c;
    };
    if (fill) return shade(*fill, false);
    return look.background;
}

void Part::paint(DrawList& list, const TextStyle& style) const {
    Rect in = inner();
    if (kind_ == Kind::Text && hasFont(style) && !text.empty()) drawText(list, style, in.x, in.y + (in.height - cx::gui::textHeight(style)) / 2, text, textColor(style, disabled));
    drawShape(list, style, in);
}

void Part::drawShape(DrawList& list, const TextStyle& style, const Rect& in) const {
    if (!look.mark_shape || *look.mark_shape == MarkShape::None || in.width < 1 || in.height < 1) return;
    Color ink = textColor(style, disabled);
    if (ink.a == 0) return;
    float stroke = std::max(0.5f, resolve(look.stroke_width, -1, 2));
    list.image(in.x, in.y, in.width, in.height, shapeIcon(*look.mark_shape, in.width, in.height, stroke, ink), ImagePlace{in.x, in.y, in.width, in.height, false, false}, BoxShape{});
}

float Part::outerWidth(float content, float parent) const {
    Edges pad = padding();
    float width = resolve(layout.width, parent, content + pad.left + pad.right);
    width = std::min(width, resolve(layout.max_width, parent, kHuge));
    return std::max({0.f, width, resolve(layout.min_width, parent, 0)});
}

float Part::outerHeight(float content, float parent) const {
    Edges pad = padding();
    float height = resolve(layout.height, parent, content + pad.top + pad.bottom);
    height = std::min(height, resolve(layout.max_height, parent, kHuge));
    return std::max({0.f, height, resolve(layout.min_height, parent, 0)});
}

float Part::textWidth(const TextStyle& parent) const {
    TextStyle own = styled(parent);
    return hasFont(own) && !text.empty() ? cx::gui::textWidth(own, text) : 0;
}

float Part::textHeight(const TextStyle& parent) const {
    TextStyle own = styled(parent);
    return hasFont(own) ? cx::gui::textHeight(own) : 0;
}

Edges Part::margins() const {
    auto side = [&](int i) { return resolve(layout.margin[i], -1, 0); };
    return Edges{side(0), side(1), side(2), side(3)};
}

Rect Part::inner() const {
    Edges pad = padding();
    return Rect{rect.x + pad.left, rect.y + pad.top, std::max(0.f, rect.width - pad.left - pad.right), std::max(0.f, rect.height - pad.top - pad.bottom)};
}

ScrollBar::ScrollBar() : track_(nullptr, false, Part::Kind::Bar), thumb_("thumb", true) { track_.parts.push_back(&thumb_); }

void ScrollBar::prepare(const TextStyle& style) {
    track_.prepare(style);
    thumb_.prepare(track_.styled(style));
}

float ScrollBar::width() const { return track_.outerWidth(0); }

float ScrollBar::space() const {
    if (!shown()) return 0;
    Edges m = margins();
    return std::max(0.f, width() + m.left + m.right);
}

Rect ScrollBar::thumbOf(const Rect& track, float view, float content, float offset) const {
    Edges pad = track_.padding();
    Rect in{track.x + pad.left, track.y + pad.top, std::max(0.f, track.width - pad.left - pad.right), std::max(0.f, track.height - pad.top - pad.bottom)};
    float height = content > 0 ? in.height * view / content : in.height;
    height = std::min(height, thumb_.resolve(thumb_.layout.max_height, in.height, kHuge));
    height = std::clamp(std::max(height, thumb_.resolve(thumb_.layout.min_height, in.height, 0)), 0.f, in.height);
    float width = std::min(thumb_.resolve(thumb_.layout.width, in.width, in.width), thumb_.resolve(thumb_.layout.max_width, in.width, kHuge));
    width = std::max({0.f, width, thumb_.resolve(thumb_.layout.min_width, in.width, 0)});
    float most = content - view;
    float at = most > 0 ? std::clamp(offset / most, 0.f, 1.f) : 0;
    return Rect{in.x + (in.width - width) / 2, in.y + (in.height - height) * at, width, height};
}

void ScrollBar::place(const Rect& track, float view, float content, float offset) {
    track_.rect = track;
    thumb_.rect = thumbOf(track, view, content, offset);
}

void ScrollBar::draw(DrawList& list, const TextStyle& style, bool colored_track) const {
    if (!shown()) return;
    track_.fill.reset();
    thumb_.fill.reset();
    if (style.scrollbar) {
        if (colored_track && !track_.authored) track_.fill = style.scrollbar->track;
        if (!thumb_.authored) thumb_.fill = style.scrollbar->thumb;
    }
    track_.draw(list, style);
    if (!thumb_.layout.hidden) thumb_.draw(list, track_.styled(style));
}

}  // namespace cx::gui
