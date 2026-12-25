#include "file.hpp"

#include <SDL3/SDL_filesystem.h>

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <utility>
#include <vector>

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

std::string fullPath(const std::string& path) {
    try {
        std::error_code failed;
        fs::path full = fs::weakly_canonical(toPath(path), failed);
        if (!failed) return toText(full);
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

static SystemFont findSystemFont() {
    std::vector<fs::path> folders;
    std::vector<std::pair<const char*, const char*>> names;
    auto variable = [](const char* name) {
        const char* value = std::getenv(name);
        return std::string(value ? value : "");
    };
#if defined(_WIN32)
    std::string windows = variable("WINDIR");
    folders.push_back(toPath(windows.empty() ? "C:/Windows" : windows) / "Fonts");
    names = {{"malgun.ttf", "malgunbd.ttf"}, {"segoeui.ttf", "segoeuib.ttf"}, {"arial.ttf", "arialbd.ttf"}};
#elif defined(__APPLE__)
    folders = {"/System/Library/Fonts", "/Library/Fonts"};
    names = {{"AppleSDGothicNeo.ttc", ""}, {"AppleGothic.ttf", ""}, {"Arial Unicode.ttf", ""}, {"Helvetica.ttc", ""}, {"Arial.ttf", "Arial Bold.ttf"}};
#else
    std::string home = variable("HOME");
    if (!home.empty()) folders.push_back(toPath(home) / ".local/share/fonts");
    folders.push_back("/usr/local/share/fonts");
    folders.push_back("/usr/share/fonts");
    names = {{"NotoSansKR-Regular.ttf", "NotoSansKR-Bold.ttf"},
             {"NotoSansKR-Regular.otf", "NotoSansKR-Bold.otf"},
             {"NotoSansCJKkr-Regular.otf", "NotoSansCJKkr-Bold.otf"},
             {"NotoSansCJK-Regular.ttc", "NotoSansCJK-Bold.ttc"},
             {"NanumGothic.ttf", "NanumGothicBold.ttf"},
             {"NotoSans-Regular.ttf", "NotoSans-Bold.ttf"},
             {"DejaVuSans.ttf", "DejaVuSans-Bold.ttf"},
             {"LiberationSans-Regular.ttf", "LiberationSans-Bold.ttf"}};
#endif
    std::size_t best = names.size();
    fs::path found;
    try {
        for (const fs::path& folder : folders) {
            std::error_code failed;
            fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, failed);
            for (; !failed && it != fs::recursive_directory_iterator(); it.increment(failed))
                for (std::size_t i = 0; i < best; ++i)
                    if (it->path().filename() == names[i].first && isFile(it->path())) {
                        best = i;
                        found = it->path();
                    }
        }
        if (found.empty()) return {};
        SystemFont result{toText(found), ""};
        fs::path bold = found.parent_path() / names[best].second;
        if (*names[best].second && isFile(bold)) result.bold = toText(bold);
        return result;
    } catch (const std::exception&) {
        return {};
    }
}

const SystemFont& systemFont() {
    static const SystemFont found = findSystemFont();
    return found;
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
