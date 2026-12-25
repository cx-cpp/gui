#pragma once
#include <string>
#include <string_view>

#include "cx/gui/ui.hpp"

namespace cx::gui {

using namespace detail;

const char* builtinIcon(std::string_view name);
ImagePtr svgIcon(const std::string& key, const std::string& text, int side, float stroke, Color color);
ImagePtr shapeIcon(MarkShape shape, float width, float height, float stroke, Color color);
void collectIconErrors(const Node& node, std::string& out);
bool isIcon(const Node& node);
float iconGap(const Node& owner);

}  // namespace cx::gui
