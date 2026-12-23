#pragma once
#include <string>

#include "cx/gui/image.hpp"

namespace cx::gui {

ImagePtr loadImage(const std::string& path, std::string& error);
std::string findFile(const std::string& folder, const std::string& path);
ImagePlace placeImage(const Image& image, const ImageFit& fit, float x, float y, float width, float height);

}  // namespace cx::gui
