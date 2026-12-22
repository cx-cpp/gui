#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace cx::gui {

class Font;

struct Color {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;
};

struct RectCommand {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;
    Color color;
};

struct TextCommand {
    const Font* font = nullptr;
    float x = 0;
    float y = 0;
    std::string text;
    int size = 16;
    Color color;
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
    void text(const Font& font, float x, float y, std::string text, int size, Color color);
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

    std::vector<DrawItem> items_;
    std::vector<ClipRect> clips_;
    std::vector<int> clip_stack_;
};

}  // namespace cx::gui
