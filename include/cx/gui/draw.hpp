#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "cx/gui/image.hpp"

namespace cx::gui {

class Font;

struct Color {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;

    bool operator==(const Color&) const = default;
};

namespace detail {

struct GradientStop {
    Color color;
    float at = 0;
    bool placed = false;
    bool pixels = false;
};

struct Gradient {
    float x = 0;
    float y = 1;
    bool corner = false;
    std::vector<GradientStop> stops;
};

using GradientPtr = std::shared_ptr<const Gradient>;

struct Shadow {
    float x = 0;
    float y = 0;
    float blur = 0;
    float spread = 0;
    Color color;

    bool operator==(const Shadow&) const = default;
};

struct BoxShape {
    float radius[4] = {0, 0, 0, 0};
    float border[4] = {0, 0, 0, 0};

    bool rounded() const { return radius[0] > 0 || radius[1] > 0 || radius[2] > 0 || radius[3] > 0; }
    bool outlined() const { return border[0] > 0 || border[1] > 0 || border[2] > 0 || border[3] > 0; }
};

struct RectCommand {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;
    Color color;
    BoxShape shape{};
    GradientPtr gradient{};
    float opacity = 1;
    bool is_shadow = false;
    Shadow shadow{};
    ImagePtr image{};
    ImagePlace place{};
};

struct TextCommand {
    const Font* font = nullptr;
    float x = 0;
    float y = 0;
    std::string text;
    int size = 16;
    Color color;
    bool heavy = false;
};

struct ClipRect {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;
};

struct DrawItem {
    bool is_text = false;
    std::size_t index = 0;
    int clip = -1;
};

class DrawList {
public:
    void rect(float x, float y, float width, float height, Color color);
    void box(float x, float y, float width, float height, Color color, const BoxShape& shape);
    void gradient(float x, float y, float width, float height, GradientPtr gradient, const BoxShape& shape);
    void shadow(float x, float y, float width, float height, const Shadow& shadow, const BoxShape& shape);
    void image(float x, float y, float width, float height, ImagePtr image, const ImagePlace& place, const BoxShape& shape);
    void pushOpacity(float opacity);
    void popOpacity();
    void text(const Font& font, float x, float y, std::string text, int size, Color color, bool heavy = false);
    void pushClip(float x, float y, float width, float height);
    void popClip();
    void clear();
    const std::vector<RectCommand>& rects() const;
    const std::vector<TextCommand>& texts() const;
    const std::vector<DrawItem>& items() const;
    const std::vector<ClipRect>& clips() const;

private:
    std::vector<RectCommand> rects_;
    std::vector<TextCommand> texts_;
    int clip() const;
    Color faded(Color color) const;

    std::vector<DrawItem> items_;
    std::vector<ClipRect> clips_;
    std::vector<int> clip_stack_;
    std::vector<float> opacity_stack_;
};

}  // namespace detail

}  // namespace cx::gui
