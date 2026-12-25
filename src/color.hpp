#pragma once
#include <string>

#include "cx/gui/draw.hpp"

namespace cx::gui {

using namespace detail;

bool parseColor(const std::string& text, Color& out);
Color mix(Color a, Color b, float amount);
Color fade(Color c, float amount);
Color hoverShade(Color c);
Color pressShade(Color c);

}  // namespace cx::gui
