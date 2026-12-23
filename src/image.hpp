#pragma once
#include <string>

#include "cx/gui/image.hpp"

namespace cx::gui {

unsigned nextImageId();
ImagePtr loadImage(const std::string& path, std::string& error);
ImagePlace placeImage(const Image& image, const ImageFit& fit, float x, float y, float width, float height);

}  // namespace cx::gui
