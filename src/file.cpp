#include "file.hpp"

#include <SDL3/SDL_filesystem.h>

#include <exception>
#include <filesystem>

namespace cx::gui {

namespace {

namespace fs = std::filesystem;

fs::path toPath(const std::string& text) {
    try {
        return fs::path(std::u8string(text.begin(), text.end()));
    } catch (const std::exception&) {
        return fs::path(text);
    }
}

std::string toText(const fs::path& path) {
    std::u8string text = path.u8string();
    return std::string(text.begin(), text.end());
}

bool isFile(const fs::path& path) {
    std::error_code ignored;
    return fs::is_regular_file(path, ignored);
}

}  // namespace

std::string findFile(const std::string& folder, const std::string& path) {
    try {
        fs::path wanted = toPath(path);
        if (wanted.empty() || wanted.is_absolute()) return path;
        if (!folder.empty() && isFile(toPath(folder) / wanted)) return toText(toPath(folder) / wanted);
        if (isFile(wanted)) return path;
        const char* program = SDL_GetBasePath();
        if (program && isFile(toPath(program) / wanted)) return toText(toPath(program) / wanted);
    } catch (const std::exception&) {
    }
    return path;
}

std::ifstream openFile(const std::string& path) {
    try {
        return std::ifstream(toPath(path), std::ios::binary);
    } catch (const std::exception&) {
        return std::ifstream(path, std::ios::binary);
    }
}

FileStamp stampOf(const std::string& path) {
    FileStamp stamp;
    try {
        fs::path file = toPath(path);
        std::error_code failed;
        auto time = fs::last_write_time(file, failed);
        if (failed) return FileStamp{};
        stamp.size = fs::file_size(file, failed);
        if (failed) return FileStamp{};
        stamp.time = static_cast<std::int64_t>(time.time_since_epoch().count());
        stamp.exists = true;
    } catch (const std::exception&) {
        return FileStamp{};
    }
    return stamp;
}

}  // namespace cx::gui
