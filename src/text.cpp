#include "text.hpp"

#include <algorithm>

#include "style.hpp"
#include "utf8.hpp"

namespace cx::gui {

using namespace detail;

namespace {

constexpr float kSlack = 0.01f;

bool isSpace(char c) { return c == ' ' || c == '\t'; }

void wrapLine(const TextStyle& style, const std::string& text, float width, std::vector<TextLine>& out) {
    std::size_t start = 0;
    std::size_t cut = 0;
    std::size_t resume = 0;
    float x = 0;
    float start_x = 0;
    float cut_x = 0;
    float resume_x = 0;
    for (std::size_t i = 0; i < text.size();) {
        std::size_t next = i;
        nextCodepoint(text, next);
        float advance = textWidth(style, text.substr(i, next - i));
        if (isSpace(text[i])) {
            if (i == 0 || resume != i) {
                cut = i;
                cut_x = x;
            }
            resume = next;
            resume_x = x + advance;
        } else {
            while (x + advance - start_x > width + kSlack && i > start) {
                if (cut > start) {
                    out.push_back({text.substr(start, cut - start), cut_x - start_x});
                    start = resume;
                    start_x = resume_x;
                } else {
                    out.push_back({text.substr(start, i - start), x - start_x});
                    start = i;
                    start_x = x;
                }
            }
        }
        x += advance;
        i = next;
    }
    out.push_back({text.substr(start), x - start_x});
}

}  // namespace

std::vector<TextLine> splitLines(const TextStyle& style, const std::string& text) {
    std::vector<TextLine> out;
    for (std::size_t from = 0;;) {
        std::size_t end = text.find('\n', from);
        std::string line = text.substr(from, end == std::string::npos ? end : end - from);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        float width = textWidth(style, line);
        out.push_back({std::move(line), width});
        if (end == std::string::npos) return out;
        from = end + 1;
    }
}

std::vector<TextLine> wrapLines(const TextStyle& style, const std::string& text, float width) {
    std::vector<TextLine> out;
    for (TextLine& line : splitLines(style, text)) {
        if (line.width <= width + kSlack)
            out.push_back(std::move(line));
        else
            wrapLine(style, line.text, width, out);
    }
    return out;
}

TextLine shortenLine(const TextStyle& style, const std::string& text, float width) {
    float full = textWidth(style, text);
    if (full <= width + kSlack) return {text, full};
    const std::string dots = "...";
    float room = width - textWidth(style, dots);
    std::size_t end = 0;
    float used = 0;
    while (end < text.size()) {
        std::size_t next = end;
        nextCodepoint(text, next);
        float advance = textWidth(style, text.substr(end, next - end));
        if (used + advance > room + kSlack) break;
        used += advance;
        end = next;
    }
    while (end > 0 && isSpace(text[end - 1])) --end;
    std::string line = text.substr(0, end) + dots;
    float shown = textWidth(style, line);
    return {std::move(line), shown};
}

std::string joinLines(const std::string& text) {
    std::string line;
    for (char c : text)
        if (c != '\r') line += c == '\n' ? ' ' : c;
    return line;
}

float longestWord(const TextStyle& style, const std::string& text) {
    float longest = 0;
    for (std::size_t from = 0; from < text.size();) {
        std::size_t end = std::min(text.find_first_of(" \t\r\n", from), text.size());
        longest = std::max(longest, textWidth(style, text.substr(from, end - from)));
        from = end + 1;
    }
    return longest;
}

}  // namespace cx::gui
