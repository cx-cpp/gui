#include "cx/gui/draw.hpp"

namespace cx::gui {

void DrawList::rect(float x, float y, float width, float height, Color color) {
    items_.push_back({false, rects_.size()});
    rects_.push_back({x, y, width, height, color});
}

void DrawList::text(const Font& font, float x, float y, std::string text, int size, Color color) {
    items_.push_back({true, texts_.size()});
    texts_.push_back({&font, x, y, std::move(text), size, color});
}

void DrawList::clear() {
    rects_.clear();
    texts_.clear();
    items_.clear();
}

const std::vector<RectCommand>& DrawList::rects() const { return rects_; }

const std::vector<TextCommand>& DrawList::texts() const { return texts_; }

const std::vector<DrawItem>& DrawList::items() const { return items_; }

}  // namespace cx::gui
