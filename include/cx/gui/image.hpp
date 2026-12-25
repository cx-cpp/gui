#pragma once
#include <memory>
#include <vector>

#include "cx/gui/layout.hpp"

namespace cx::gui {

namespace detail {

struct Image {
    unsigned id = 0;
    int width = 0;
    int height = 0;
    std::vector<unsigned char> pixels;
};

using ImagePtr = std::shared_ptr<const Image>;

enum class ImageSize { Exact, Cover, Contain, Fill, ScaleDown };

struct ImageFit {
    ImageSize size = ImageSize::Exact;
    Length width;
    Length height;
    Length x{0, Length::Unit::Percent};
    Length y{0, Length::Unit::Percent};
    bool repeat_x = true;
    bool repeat_y = true;
};

struct ImagePlace {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;
    bool repeat_x = false;
    bool repeat_y = false;
};

}  // namespace detail

}  // namespace cx::gui
