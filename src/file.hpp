#pragma once
#include <cstdint>
#include <fstream>
#include <string>

namespace cx::gui {

struct FileStamp {
    std::int64_t time = 0;
    std::uintmax_t size = 0;
    bool exists = false;

    bool operator==(const FileStamp&) const = default;
};

std::string findFile(const std::string& folder, const std::string& path);
std::ifstream openFile(const std::string& path);
std::string systemFont();
FileStamp stampOf(const std::string& path);

}  // namespace cx::gui
