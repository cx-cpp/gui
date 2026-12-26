#pragma once
#include <string>

namespace cx::gui {

enum class LineEnd { CRLF, LF };

bool readText(const std::string& path, std::string& out);
bool writeText(const std::string& path, const std::string& text);
bool writeText(const std::string& path, const std::string& text, LineEnd end);

}  // namespace cx::gui
