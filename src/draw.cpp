#include "cx/gui/draw.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace cx::gui {

using namespace detail;

void DrawList::rect(float x, float y, float width, float height, Color color) {
    items_.push_back({false, rects_.size(), clip()});
    rects_.push_back({x, y, width, height, faded(color)});
}

void DrawList::box(float x, float y, float width, float height, Color color, const BoxShape& shape) {
    rect(x, y, width, height, color);
    rects_.back().shape = shape;
}

void DrawList::gradient(float x, float y, float width, float height, GradientPtr gradient, const BoxShape& shape) {
    if (!gradient || gradient->stops.empty()) return;
    box(x, y, width, height, gradient->stops.front().color, shape);
    rects_.back().gradient = std::move(gradient);
    rects_.back().opacity = opacity_stack_.empty() ? 1 : opacity_stack_.back();
}

void DrawList::shadow(float x, float y, float width, float height, const Shadow& shadow, const BoxShape& shape) {
    box(x, y, width, height, shadow.color, shape);
    rects_.back().is_shadow = true;
    rects_.back().shadow = shadow;
}

void DrawList::image(float x, float y, float width, float height, ImagePtr image, const ImagePlace& place, const BoxShape& shape) {
    if (!image) return;
    box(x, y, width, height, Color{255, 255, 255, 255}, shape);
    rects_.back().image = std::move(image);
    rects_.back().place = place;
    rects_.back().opacity = opacity_stack_.empty() ? 1 : opacity_stack_.back();
}

void DrawList::pushOpacity(float opacity) { opacity_stack_.push_back((opacity_stack_.empty() ? 1 : opacity_stack_.back()) * std::clamp(opacity, 0.f, 1.f)); }

void DrawList::popOpacity() {
    if (!opacity_stack_.empty()) opacity_stack_.pop_back();
}

Color DrawList::faded(Color color) const {
    if (!opacity_stack_.empty()) color.a = static_cast<std::uint8_t>(std::lround(static_cast<float>(color.a) * opacity_stack_.back()));
    return color;
}

void DrawList::text(const Font& font, float x, float y, std::string text, int size, Color color, bool heavy) {
    items_.push_back({true, texts_.size(), clip()});
    texts_.push_back({&font, x, y, std::move(text), size, faded(color), heavy});
}

int DrawList::clip() const { return clip_stack_.empty() ? -1 : clip_stack_.back(); }

void DrawList::pushClip(float x, float y, float width, float height) {
    float right = x + width;
    float bottom = y + height;
    if (!clip_stack_.empty()) {
        const ClipRect& outer = clips_[static_cast<std::size_t>(clip_stack_.back())];
        x = std::max(x, outer.x);
        y = std::max(y, outer.y);
        right = std::min(right, outer.x + outer.width);
        bottom = std::min(bottom, outer.y + outer.height);
    }
    clip_stack_.push_back(static_cast<int>(clips_.size()));
    clips_.push_back({x, y, std::max(0.f, right - x), std::max(0.f, bottom - y)});
}

void DrawList::popClip() {
    if (!clip_stack_.empty()) clip_stack_.pop_back();
}

void DrawList::clear() {
    clips_.clear();
    clip_stack_.clear();
    opacity_stack_.clear();
    rects_.clear();
    texts_.clear();
    items_.clear();
}

const std::vector<RectCommand>& DrawList::rects() const { return rects_; }

const std::vector<TextCommand>& DrawList::texts() const { return texts_; }

const std::vector<DrawItem>& DrawList::items() const { return items_; }

const std::vector<ClipRect>& DrawList::clips() const { return clips_; }

}  // namespace cx::gui
