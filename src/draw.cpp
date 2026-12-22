#include "cx/gui/draw.hpp"

namespace cx::gui {

void DrawList::rect(float x, float y, float width, float height, Color color) {
    rects_.push_back({x, y, width, height, color});
}

void DrawList::clear() { rects_.clear(); }

const std::vector<RectCommand>& DrawList::rects() const { return rects_; }

}  // namespace cx::gui
