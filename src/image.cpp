#include "image.hpp"

#include <SDL3/SDL_filesystem.h>

#include <algorithm>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 16384
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace cx::gui {

namespace {

namespace fs = std::filesystem;

fs::path toPath(const std::string& text) { return fs::path(std::u8string(text.begin(), text.end())); }

std::string toText(const fs::path& path) {
    std::u8string text = path.u8string();
    return std::string(text.begin(), text.end());
}

bool isFile(const fs::path& path) {
    std::error_code ignored;
    return fs::is_regular_file(path, ignored);
}

ImagePtr decode(const std::string& path, std::string& error) {
    std::ifstream file(toPath(path), std::ios::binary);
    if (!file) {
        error = "cannot open the image: " + path;
        return nullptr;
    }
    std::vector<unsigned char> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    int width = 0;
    int height = 0;
    unsigned char* pixels = nullptr;
    if (data.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()))
        pixels = stbi_load_from_memory(data.data(), static_cast<int>(data.size()), &width, &height, nullptr, 4);
    if (!pixels) {
        error = "not a PNG or JPG image: " + path;
        return nullptr;
    }
    std::unique_ptr<unsigned char, void (*)(void*)> owner(pixels, stbi_image_free);

    static unsigned next_id = 0;
    auto image = std::make_shared<Image>();
    image->id = ++next_id;
    image->width = width;
    image->height = height;
    image->pixels.assign(pixels, pixels + static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4);
    for (std::size_t i = 0; i < image->pixels.size(); i += 4)
        for (std::size_t k = 0; k < 3; ++k) image->pixels[i + k] = static_cast<unsigned char>((image->pixels[i + k] * image->pixels[i + 3] + 127) / 255);
    return image;
}

float lengthOf(const Length& length, float parent, float fallback) {
    if (length.unit == Length::Unit::Px) return length.value;
    if (length.unit == Length::Unit::Percent) return parent * length.value / 100;
    return fallback;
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

ImagePtr loadImage(const std::string& path, std::string& error) {
    static std::map<std::string, std::weak_ptr<const Image>> loaded;
    std::string found = findFile("", path);
    if (ImagePtr image = loaded[found].lock()) return image;
    std::erase_if(loaded, [](const auto& entry) { return entry.second.expired(); });
    ImagePtr image;
    try {
        image = decode(found, error);
    } catch (const std::exception&) {
        error = "cannot open the image: " + path;
    }
    if (image) loaded[found] = image;
    return image;
}

ImagePlace placeImage(const Image& image, const ImageFit& fit, float x, float y, float width, float height) {
    float iw = static_cast<float>(image.width);
    float ih = static_cast<float>(image.height);
    float cover = std::max(width / iw, height / ih);
    float contain = std::min(width / iw, height / ih);
    float w = iw;
    float h = ih;
    if (fit.size == ImageSize::Fill) {
        w = width;
        h = height;
    } else if (fit.size == ImageSize::Exact) {
        bool auto_w = fit.width.unit == Length::Unit::Auto;
        bool auto_h = fit.height.unit == Length::Unit::Auto;
        w = lengthOf(fit.width, width, iw);
        h = lengthOf(fit.height, height, ih);
        if (auto_w && !auto_h) w = h * iw / ih;
        if (auto_h && !auto_w) h = w * ih / iw;
    } else {
        float scale = fit.size == ImageSize::Cover ? cover : fit.size == ImageSize::Contain ? contain : std::min(1.f, contain);
        w = iw * scale;
        h = ih * scale;
    }
    auto shift = [](const Length& at, float room) { return at.unit == Length::Unit::Percent ? room * at.value / 100 : at.value; };
    return ImagePlace{x + shift(fit.x, width - w), y + shift(fit.y, height - h), w, h, fit.repeat_x, fit.repeat_y};
}

}  // namespace cx::gui
