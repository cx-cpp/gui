#pragma once
#include <string>
#include <vector>

#include "cx/gui/ui.hpp"

namespace cx::gui {

using namespace detail;

struct TextLine {
    std::string text;
    float width = 0;
};

std::vector<TextLine> splitLines(const TextStyle& style, const std::string& text);
std::vector<TextLine> wrapLines(const TextStyle& style, const std::string& text, float width);
TextLine shortenLine(const TextStyle& style, const std::string& text, float width);
std::string joinLines(const std::string& text);
float longestWord(const TextStyle& style, const std::string& text);

}  // namespace cx::gui
