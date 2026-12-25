#include "icon.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <memory>
#include <sstream>
#include <vector>

#include "file.hpp"
#include "image.hpp"
#include "style.hpp"

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#endif
#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvg.h"
#include "nanosvgrast.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace cx::gui {

using namespace detail;

struct BuiltinIcon {
    const char* name;
    const char* svg;
};

extern const BuiltinIcon kBuiltinIcons[];
extern const std::size_t kBuiltinIconCount;

namespace {

struct SvgDeleter {
    void operator()(NSVGimage* image) const { nsvgDelete(image); }
};

using SvgPtr = std::unique_ptr<NSVGimage, SvgDeleter>;

SvgPtr parse(const std::string& text) {
    std::string copy = text;
    return SvgPtr(nsvgParse(copy.data(), "px", 96));
}

NSVGrasterizer* rasterizer() {
    struct Holder {
        NSVGrasterizer* r = nsvgCreateRasterizer();
        ~Holder() { nsvgDeleteRasterizer(r); }
    };
    static Holder holder;
    return holder.r;
}

ImagePtr tinted(std::vector<unsigned char>& rgba, int width, int height, Color color) {
    Image icon;
    icon.id = nextImageId();
    icon.width = width;
    icon.height = height;
    icon.pixels.resize(rgba.size());
    for (std::size_t i = 0; i + 3 < rgba.size(); i += 4) {
        float alpha = static_cast<float>(color.a) / 255 * static_cast<float>(rgba[i + 3]) / 255;
        icon.pixels[i] = static_cast<unsigned char>(static_cast<float>(color.r) * alpha);
        icon.pixels[i + 1] = static_cast<unsigned char>(static_cast<float>(color.g) * alpha);
        icon.pixels[i + 2] = static_cast<unsigned char>(static_cast<float>(color.b) * alpha);
        icon.pixels[i + 3] = static_cast<unsigned char>(255 * alpha);
    }
    return std::make_shared<const Image>(std::move(icon));
}

std::vector<unsigned char> rasterize(NSVGimage* image, float tx, float ty, float scale, int width, int height) {
    std::vector<unsigned char> rgba(static_cast<std::size_t>(width * height) * 4, 0);
    nsvgRasterize(rasterizer(), image, tx, ty, scale, rgba.data(), width, height, width * 4);
    return rgba;
}

struct Made {
    std::string key;
    int width;
    int height;
    float stroke;
    Color color;
    ImagePtr image;
};

ImagePtr remembered(std::vector<Made>& made, const std::string& key, int width, int height, float stroke, Color color) {
    for (const Made& m : made)
        if (m.key == key && m.width == width && m.height == height && m.stroke == stroke && m.color == color) return m.image;
    return nullptr;
}

void remember(std::vector<Made>& made, Made m) {
    if (made.size() >= 128) made.erase(made.begin());
    made.push_back(std::move(m));
}

const char* markName(MarkShape shape) {
    switch (shape) {
        case MarkShape::Check: return "check";
        case MarkShape::Dash: return "minus";
        case MarkShape::Cross: return "close";
        case MarkShape::ChevronDown: return "chevron-down";
        case MarkShape::ChevronRight: return "chevron-right";
        case MarkShape::ChevronUp: return "chevron-up";
        case MarkShape::ChevronLeft: return "chevron-left";
        default: return nullptr;
    }
}

std::string number(float v) {
    std::ostringstream out;
    out << v;
    return out.str();
}

class Icon : public Node {
public:
    explicit Icon(std::string source) : source_(std::move(source)) {
        bool file = source_.find_first_of("./\\") != std::string::npos;
        if (!file) {
            if (const char* svg = builtinIcon(source_)) {
                svg_ = svg;
                names.push_back(source_);
            } else {
                error_ = "Unknown icon: " + source_ + "\n";
            }
            return;
        }
        std::string lower = source_;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (lower.size() >= 4 && lower.compare(lower.size() - 4, 4, ".svg") == 0) {
            std::ifstream in = openFile(findFile("", source_));
            std::ostringstream text;
            if (in) text << in.rdbuf();
            svg_ = text.str();
            if (svg_.empty() || !parse(svg_)) {
                svg_.clear();
                error_ = "Cannot read icon: " + source_ + "\n";
            }
            return;
        }
        std::string error;
        picture_ = loadImage(source_, error);
        if (!picture_) error_ = "Cannot read icon: " + source_ + "\n";
    }

    const char* type() const override { return "icon"; }

    void measure(const TextStyle& style) override {
        Edges pad = padding();
        float side = std::max(0.f, resolve(look.icon_size, -1, static_cast<float>(style.size)));
        rect.width = side + pad.left + pad.right;
        rect.height = side + pad.top + pad.bottom;
    }

    void paint(DrawList& list, const TextStyle& style) const override {
        Edges pad = padding();
        float width = rect.width - pad.left - pad.right;
        float height = rect.height - pad.top - pad.bottom;
        float side = std::min(width, height);
        if (side < 1) return;
        float x = rect.x + pad.left + (width - side) / 2;
        float y = rect.y + pad.top + (height - side) / 2;
        if (picture_) {
            float scale = std::min(side / static_cast<float>(picture_->width), side / static_cast<float>(picture_->height));
            float w = static_cast<float>(picture_->width) * scale;
            float h = static_cast<float>(picture_->height) * scale;
            float px = x + (side - w) / 2;
            float py = y + (side - h) / 2;
            list.image(px, py, w, h, picture_, ImagePlace{px, py, w, h, false, false}, BoxShape{});
            return;
        }
        if (svg_.empty()) return;
        Color ink = textColor(style, disabled);
        if (ink.a == 0) return;
        float stroke = look.stroke_width.unit == Length::Unit::Auto ? -1 : std::max(0.f, resolve(look.stroke_width, -1, 0)) * 2;
        ImagePtr image = svgIcon(source_, svg_, std::max(1, static_cast<int>(std::lround(side * 2))), stroke, ink);
        if (image) list.image(x, y, side, side, image, ImagePlace{x, y, side, side, false, false}, BoxShape{});
    }

    const std::string& error() const { return error_; }

private:
    std::string source_;
    std::string error_;
    std::string svg_;
    ImagePtr picture_;
};

}  // namespace

const char* builtinIcon(std::string_view name) {
    for (std::size_t i = 0; i < kBuiltinIconCount; ++i)
        if (name == kBuiltinIcons[i].name) return kBuiltinIcons[i].svg;
    return nullptr;
}

void collectIconErrors(const Node& node, std::string& out) {
    if (const auto* icon = dynamic_cast<const Icon*>(&node)) out += icon->error();
    for (const NodePtr& child : node.children) collectIconErrors(*child, out);
    for (const Node* part : node.parts)
        if (!part->part_name) collectIconErrors(*part, out);
}

bool isIcon(const Node& node) { return dynamic_cast<const Icon*>(&node) != nullptr; }

float iconGap(const Node& owner) { return std::max(0.f, owner.resolve(owner.layout.column_gap, -1, 6)); }

ImagePtr svgIcon(const std::string& key, const std::string& text, int side, float stroke, Color color) {
    static std::vector<Made> made;
    if (ImagePtr found = remembered(made, key, side, side, stroke, color)) return found;
    static std::map<std::string, SvgPtr> parsed;
    auto it = parsed.find(key);
    if (it == parsed.end()) {
        if (parsed.size() >= 256) parsed.clear();
        it = parsed.emplace(key, parse(text)).first;
    }
    NSVGimage* image = it->second.get();
    if (!image || image->width <= 0 || image->height <= 0) return nullptr;
    float scale = static_cast<float>(side) / std::max(image->width, image->height);
    float tx = (static_cast<float>(side) - image->width * scale) / 2;
    float ty = (static_cast<float>(side) - image->height * scale) / 2;
    std::vector<float> widths;
    for (NSVGshape* shape = image->shapes; shape; shape = shape->next) {
        widths.push_back(shape->strokeWidth);
        if (stroke >= 0) shape->strokeWidth = stroke / scale;
    }
    std::vector<unsigned char> rgba = rasterize(image, tx, ty, scale, side, side);
    std::size_t i = 0;
    for (NSVGshape* shape = image->shapes; shape; shape = shape->next) shape->strokeWidth = widths[i++];
    ImagePtr result = tinted(rgba, side, side, color);
    remember(made, Made{key, side, side, stroke, color, result});
    return result;
}

ImagePtr shapeIcon(MarkShape shape, float width, float height, float stroke, Color color) {
    static std::vector<Made> made;
    int w = std::max(1, static_cast<int>(std::lround(width * 2)));
    int h = std::max(1, static_cast<int>(std::lround(height * 2)));
    std::string key = std::to_string(static_cast<int>(shape));
    if (ImagePtr found = remembered(made, key, w, h, stroke, color)) return found;
    float W = static_cast<float>(w);
    float H = static_cast<float>(h);
    float s = stroke * 2;
    SvgPtr image;
    if (const char* name = markName(shape)) {
        image = parse(builtinIcon(name));
        if (!image) return nullptr;
        float p = std::min({s / 2, W / 2, H / 2});
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (NSVGshape* sh = image->shapes; sh; sh = sh->next)
            for (NSVGpath* path = sh->paths; path; path = path->next)
                for (int i = 0; i < path->npts; ++i) {
                    x0 = std::min(x0, path->pts[i * 2]);
                    x1 = std::max(x1, path->pts[i * 2]);
                    y0 = std::min(y0, path->pts[i * 2 + 1]);
                    y1 = std::max(y1, path->pts[i * 2 + 1]);
                }
        float bw = x1 - x0;
        float bh = y1 - y0;
        for (NSVGshape* sh = image->shapes; sh; sh = sh->next) {
            sh->strokeWidth = s;
            sh->strokeLineCap = NSVG_CAP_ROUND;
            sh->strokeLineJoin = NSVG_JOIN_ROUND;
            for (NSVGpath* path = sh->paths; path; path = path->next)
                for (int i = 0; i < path->npts; ++i) {
                    float& x = path->pts[i * 2];
                    float& y = path->pts[i * 2 + 1];
                    x = p + (bw > 0 ? (x - x0) / bw : 0.5f) * (W - 2 * p);
                    y = p + (bh > 0 ? (y - y0) / bh : 0.5f) * (H - 2 * p);
                }
        }
    } else if (shape == MarkShape::Dot) {
        std::string svg = "<svg viewBox=\"0 0 " + number(W) + " " + number(H) + "\"><circle cx=\"" + number(W / 2) + "\" cy=\"" + number(H / 2) + "\" r=\"" + number(std::min(W, H) / 2) + "\" fill=\"#000\"/></svg>";
        image = parse(svg);
    } else if (shape == MarkShape::Triangle) {
        std::string svg = "<svg viewBox=\"0 0 " + number(W) + " " + number(H) + "\"><polygon points=\"0,0 " + number(W) + ",0 " + number(W / 2) + "," + number(H) + "\" fill=\"#000\"/></svg>";
        image = parse(svg);
    }
    if (!image) return nullptr;
    std::vector<unsigned char> rgba = rasterize(image.get(), 0, 0, 1, w, h);
    ImagePtr result = tinted(rgba, w, h, color);
    remember(made, Made{key, w, h, stroke, color, result});
    return result;
}

NodePtr icon(const std::string& source) { return std::make_unique<Icon>(source); }

}  // namespace cx::gui
