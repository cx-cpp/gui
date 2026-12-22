#include "cx/gui/draw.hpp"

#include <algorithm>
#include <utility>

namespace cx::gui {

void DrawList::rect(float x, float y, float width, float height, Color color) {
    items_.push_back({false, rects_.size(), clip()});
    rects_.push_back({x, y, width, height, color});
}

void DrawList::text(const Font& font, float x, float y, std::string text, int size, Color color) {
    items_.push_back({true, texts_.size(), clip()});
    texts_.push_back({&font, x, y, std::move(text), size, color});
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
    rects_.clear();
    texts_.clear();
    items_.clear();
}

const std::vector<RectCommand>& DrawList::rects() const { return rects_; }

const std::vector<TextCommand>& DrawList::texts() const { return texts_; }

const std::vector<DrawItem>& DrawList::items() const { return items_; }

const std::vector<ClipRect>& DrawList::clips() const { return clips_; }

}  // namespace cx::gui
