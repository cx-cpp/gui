#pragma once
// CPU rasteriser for cx::gui::DrawData. Needs no window or GPU: used for tests, screenshots
// and as the reference for what GPU backends must reproduce.
#include <vector>

#include "cx/gui/context.h"

namespace cx::gui {

struct Image {
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;  // w*h*4, opaque after render()
};

namespace software {
void render(const DrawData& data, const FontAtlas& atlas, Image& out, Color clear);
bool savePng(const Image& img, const char* path);
}  // namespace software

}  // namespace cx::gui
