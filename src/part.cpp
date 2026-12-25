#include "part.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

#include "image.hpp"
#include "style.hpp"

namespace cx::gui {

namespace {

constexpr float kHuge = std::numeric_limits<float>::infinity();

float segment(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax;
    float dy = by - ay;
    float length = dx * dx + dy * dy;
    float t = length > 0 ? std::clamp(((px - ax) * dx + (py - ay) * dy) / length, 0.f, 1.f) : 0;
    return std::hypot(px - ax - t * dx, py - ay - t * dy);
}

bool inTriangle(float px, float py, float w, float h) {
    if (py < 0 || py > h) return false;
    float half = w / 2 * (1 - py / h);
    return std::abs(px - w / 2) <= half;
}

}  // namespace

ImagePtr shapeIcon(MarkShape shape, float width, float height, float stroke, Color color) {
    struct Made {
        MarkShape shape;
        int width;
        int height;
        float stroke;
        Color color;
        ImagePtr icon;
    };
    static std::vector<Made> made;
    int w = std::max(1, static_cast<int>(std::lround(width * 2)));
    int h = std::max(1, static_cast<int>(std::lround(height * 2)));
    for (const Made& m : made)
        if (m.shape == shape && m.width == w && m.height == h && m.stroke == stroke && m.color == color) return m.icon;
    float W = static_cast<float>(w);
    float H = static_cast<float>(h);
    float s = stroke * 2;
    float p = std::min({s / 2, W / 2, H / 2});
    std::vector<std::array<float, 4>> lines;
    if (shape == MarkShape::Check) lines = {{p, H * 0.5f, W * 0.38f, H - p}, {W * 0.38f, H - p, W - p, p}};
    if (shape == MarkShape::Dash) lines = {{p, H / 2, W - p, H / 2}};
    if (shape == MarkShape::ChevronDown) lines = {{p, p, W / 2, H - p}, {W / 2, H - p, W - p, p}};
    if (shape == MarkShape::ChevronRight) lines = {{p, p, W - p, H / 2}, {W - p, H / 2, p, H - p}};
    if (shape == MarkShape::ChevronUp) lines = {{p, H - p, W / 2, p}, {W / 2, p, W - p, H - p}};
    if (shape == MarkShape::ChevronLeft) lines = {{W - p, p, p, H / 2}, {p, H / 2, W - p, H - p}};
    if (shape == MarkShape::Cross) lines = {{p, p, W - p, H - p}, {W - p, p, p, H - p}};
    Image icon;
    icon.id = nextImageId();
    icon.width = w;
    icon.height = h;
    icon.pixels.resize(static_cast<std::size_t>(w * h) * 4);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            float cx = static_cast<float>(x) + 0.5f;
            float cy = static_cast<float>(y) + 0.5f;
            float cover = 0;
            if (shape == MarkShape::Dot) {
                cover = std::clamp(std::min(W, H) / 2 + 0.5f - std::hypot(cx - W / 2, cy - H / 2), 0.f, 1.f);
            } else if (shape == MarkShape::Triangle) {
                for (int i = 0; i < 16; ++i) cover += inTriangle(static_cast<float>(x) + (static_cast<float>(i % 4) + 0.5f) / 4, static_cast<float>(y) + (static_cast<float>(i / 4) + 0.5f) / 4, W, H) ? 1.f / 16 : 0;
            } else {
                float away = kHuge;
                for (const auto& l : lines) away = std::min(away, segment(cx, cy, l[0], l[1], l[2], l[3]));
                cover = std::clamp(s / 2 + 0.5f - away, 0.f, 1.f);
            }
            float alpha = static_cast<float>(color.a) / 255 * cover;
            unsigned char* px = &icon.pixels[static_cast<std::size_t>(y * w + x) * 4];
            px[0] = static_cast<unsigned char>(static_cast<float>(color.r) * alpha);
            px[1] = static_cast<unsigned char>(static_cast<float>(color.g) * alpha);
            px[2] = static_cast<unsigned char>(static_cast<float>(color.b) * alpha);
            px[3] = static_cast<unsigned char>(255 * alpha);
        }
    if (made.size() >= 64) made.erase(made.begin());
    made.push_back({shape, w, h, stroke, color, std::make_shared<const Image>(std::move(icon))});
    return made.back().icon;
}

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
