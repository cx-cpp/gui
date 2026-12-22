#pragma once
#include <cstdint>
#include <vector>

namespace cx::gui {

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

class DrawList {
public:
    void rect(float x, float y, float width, float height, Color color);
    void clear();
    const std::vector<RectCommand>& rects() const;

private:
    std::vector<RectCommand> rects_;
};

}  // namespace cx::gui
