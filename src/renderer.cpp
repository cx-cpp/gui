#include "cx/gui/renderer.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <unordered_map>
#include <vector>

#include "cx/gui/font.hpp"
#include "utf8.hpp"

namespace cx::gui {

using namespace detail;

namespace {

struct GlyphKey {
    unsigned font = 0;
    int size = 0;
    std::uint32_t codepoint = 0;
    bool operator==(const GlyphKey&) const = default;
};

struct GlyphKeyHash {
    std::size_t operator()(const GlyphKey& k) const {
        std::size_t h = k.font;
        h = h * 1000003u ^ static_cast<std::size_t>(k.size);
        h = h * 1000003u ^ static_cast<std::size_t>(k.codepoint);
        return h;
    }
};

struct GlyphTexture {
    SDL_Texture* texture = nullptr;
    int width = 0;
    int height = 0;
    int xoff = 0;
    int yoff = 0;
    float advance = 0;
};

struct CornerKey {
    int radius = 0;
    int border_x = 0;
    int border_y = 0;
    int corner = 0;
    bool operator==(const CornerKey&) const = default;
};

struct CornerKeyHash {
    std::size_t operator()(const CornerKey& k) const {
        std::size_t h = static_cast<std::size_t>(k.radius);
        h = h * 1000003u ^ static_cast<std::size_t>(k.border_x + 1);
        h = h * 1000003u ^ static_cast<std::size_t>(k.border_y + 1);
        return h * 4 + static_cast<std::size_t>(k.corner);
    }
};

constexpr int kFilled = -1;
constexpr std::size_t kMaxCorners = 256;

bool insideCorner(const CornerKey& k, float x, float y) {
    float r = static_cast<float>(k.radius);
    bool in_curve = x < r && y < r;
    if (in_curve && (r - x) * (r - x) + (r - y) * (r - y) > r * r) return false;
    if (k.border_x == kFilled) return true;
    float bx = static_cast<float>(k.border_x);
    float by = static_cast<float>(k.border_y);
    if (x < bx || y < by) return true;
    if (!in_curve || r <= bx || r <= by) return false;
    float dx = (r - x) / (r - bx);
    float dy = (r - y) / (r - by);
    return dx * dx + dy * dy > 1;
}

std::uint8_t cornerCoverage(const CornerKey& k, int x, int y) {
    constexpr int kSamples = 8;
    if (k.border_x == kFilled) {
        float r = static_cast<float>(k.radius);
        auto distance = [&](int px, int py) { return (r - static_cast<float>(px)) * (r - static_cast<float>(px)) + (r - static_cast<float>(py)) * (r - static_cast<float>(py)); };
        if (x >= k.radius || y >= k.radius || distance(x, y) <= r * r) return 255;
        if (distance(x + 1, y + 1) >= r * r) return 0;
    }
    int count = 0;
    for (int sy = 0; sy < kSamples; ++sy)
        for (int sx = 0; sx < kSamples; ++sx)
            count += insideCorner(k, static_cast<float>(x) + (static_cast<float>(sx) + 0.5f) / kSamples, static_cast<float>(y) + (static_cast<float>(sy) + 0.5f) / kSamples);
    return static_cast<std::uint8_t>(count * 255 / (kSamples * kSamples));
}

void fitRadii(const float (&r)[4], int width, int height, int (&out)[4]) {
    float scale = 1;
    auto fit = [&](float sum, int room) {
        if (sum > static_cast<float>(room)) scale = std::min(scale, static_cast<float>(room) / sum);
    };
    fit(r[0] + r[1], width);
    fit(r[3] + r[2], width);
    fit(r[0] + r[3], height);
    fit(r[1] + r[2], height);
    for (int i = 0; i < 4; ++i) out[i] = static_cast<int>(r[i] * scale + 0.001f);
}

std::uint8_t boxCoverage(int width, int height, const int (&radius)[4], int x, int y) {
    if (x < 0 || y < 0 || x >= width || y >= height) return 0;
    if (x < radius[0] && y < radius[0]) return cornerCoverage({radius[0], kFilled, kFilled, 0}, x, y);
    if (x >= width - radius[1] && y < radius[1]) return cornerCoverage({radius[1], kFilled, kFilled, 0}, width - 1 - x, y);
    if (x >= width - radius[2] && y >= height - radius[2]) return cornerCoverage({radius[2], kFilled, kFilled, 0}, width - 1 - x, height - 1 - y);
    if (x < radius[3] && y >= height - radius[3]) return cornerCoverage({radius[3], kFilled, kFilled, 0}, x, height - 1 - y);
    return 255;
}

void boxBlur(const float* in, float* out, int count, int stride, int size, int shift) {
    auto at = [&](int i) { return i >= 0 && i < count ? in[static_cast<std::ptrdiff_t>(i) * stride] : 0.f; };
    int first = -(size / 2) + shift;
    double sum = 0;
    for (int i = 0; i < size; ++i) sum += at(first + i);
    for (int i = 0; i < count; ++i) {
        out[static_cast<std::ptrdiff_t>(i) * stride] = static_cast<float>(sum / size);
        sum += at(first + i + size) - at(first + i);
    }
}

void blur(std::vector<float>& mask, int width, int height, int radius) {
    int size = static_cast<int>(static_cast<float>(radius) / 2 * 3 * std::sqrt(2 * 3.14159265f) / 4 + 0.5f);
    if (size < 2) return;
    std::vector<float> other(mask.size());
    bool even = size % 2 == 0;
    for (int pass = 0; pass < 3; ++pass) {
        int width_of_box = even && pass == 2 ? size + 1 : size;
        int shift = even && pass == 1 ? 1 : 0;
        for (int y = 0; y < height; ++y) {
            std::ptrdiff_t row = static_cast<std::ptrdiff_t>(y) * width;
            boxBlur(mask.data() + row, other.data() + row, width, 1, width_of_box, shift);
        }
        for (int x = 0; x < width; ++x) boxBlur(other.data() + x, mask.data() + x, height, width, width_of_box, shift);
    }
}

struct Span {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    std::uint8_t cover = 255;
};

std::vector<Span> makeSpans(int width, int height, const int (&radius)[4]) {
    std::vector<Span> out;
    int top = std::max(radius[0], radius[1]);
    int bottom = std::max(radius[2], radius[3]);
    auto row = [&](int y) {
        int left_part = std::min(width, std::max(y < radius[0] ? radius[0] : 0, y >= height - radius[3] ? radius[3] : 0));
        int right_part = std::max(left_part, width - std::max(y < radius[1] ? radius[1] : 0, y >= height - radius[2] ? radius[2] : 0));
        Span now{0, y, 0, y + 1, 0};
        auto add = [&](int from, int to, std::uint8_t cover) {
            if (to <= from) return;
            if (cover != now.cover) {
                if (now.cover && now.right > now.left) out.push_back(now);
                now.left = from;
                now.cover = cover;
            }
            now.right = to;
        };
        for (int x = 0; x < left_part; ++x) add(x, x + 1, boxCoverage(width, height, radius, x, y));
        add(left_part, right_part, 255);
        for (int x = right_part; x < width; ++x) add(x, x + 1, boxCoverage(width, height, radius, x, y));
        if (now.cover && now.right > now.left) out.push_back(now);
    };
    int low = std::min(top, height);
    int high = std::max(low, height - bottom);
    for (int y = 0; y < low; ++y) row(y);
    if (high > low) out.push_back({0, low, width, high, 255});
    for (int y = high; y < height; ++y) row(y);
    return out;
}

constexpr float kMinTile = 128;
constexpr std::size_t kMaxSpans = 64;
constexpr float kMaxBlur = 200;
constexpr float kMaxOffset = 2000;
constexpr int kMaxShadowSize = 4096;
constexpr std::size_t kMaxShadows = 64;

struct Band {
    float from = 0;
    float to = 0;
    SDL_FColor first{};
    SDL_FColor last{};
};

struct GradientLine {
    float x = 0;
    float y = 0;
    float offset = 0;
    std::vector<Band> bands;

    float at(float px, float py) const { return px * x + py * y + offset; }
};

SDL_FColor floatColor(Color c, float opacity) {
    return SDL_FColor{static_cast<float>(c.r) / 255, static_cast<float>(c.g) / 255, static_cast<float>(c.b) / 255, static_cast<float>(c.a) / 255 * opacity};
}

GradientLine makeLine(const Gradient& g, float left, float top, float width, float height, float opacity) {
    float dx = g.corner ? g.x * height : g.x;
    float dy = g.corner ? g.y * width : g.y;
    float size = std::sqrt(dx * dx + dy * dy);
    dx /= size;
    dy /= size;
    float length = std::max(0.001f, std::abs(width * dx) + std::abs(height * dy));

    GradientLine line;
    line.x = dx / length;
    line.y = dy / length;
    line.offset = 0.5f - (left + width / 2) * line.x - (top + height / 2) * line.y;

    std::size_t count = g.stops.size();
    std::vector<float> at(count, -1e9f);
    std::vector<bool> placed(count);
    for (std::size_t i = 0; i < count; ++i) {
        placed[i] = g.stops[i].placed;
        if (placed[i]) at[i] = g.stops[i].pixels ? g.stops[i].at / length : g.stops[i].at;
    }
    if (!placed[0]) at[0] = 0;
    if (!placed[count - 1]) at[count - 1] = 1;
    placed[0] = placed[count - 1] = true;
    float highest = at[0];
    for (std::size_t i = 0; i < count; ++i)
        if (placed[i]) highest = at[i] = std::max(at[i], highest);
    for (std::size_t i = 1; i < count; ++i) {
        if (placed[i]) continue;
        std::size_t next = i;
        while (!placed[next]) ++next;
        at[i] = at[i - 1] + (at[next] - at[i - 1]) / static_cast<float>(next - i + 1);
    }

    SDL_FColor color = floatColor(g.stops[0].color, opacity);
    line.bands.push_back({-1e9f, at[0], color, color});
    for (std::size_t i = 1; i < count; ++i) {
        SDL_FColor a = floatColor(g.stops[i - 1].color, opacity);
        SDL_FColor b = floatColor(g.stops[i].color, opacity);
        if (a.a <= 0) a = SDL_FColor{b.r, b.g, b.b, 0};
        if (b.a <= 0) b = SDL_FColor{a.r, a.g, a.b, 0};
        if (at[i] > at[i - 1]) line.bands.push_back({at[i - 1], at[i], a, b});
    }
    color = floatColor(g.stops[count - 1].color, opacity);
    line.bands.push_back({at[count - 1], 1e9f, color, color});
    return line;
}

struct Corner {
    float x = 0;
    float y = 0;
    float u = 0;
    float v = 0;
    float t = 0;
};

std::vector<Corner> cutPolygon(const std::vector<Corner>& in, float limit, bool above) {
    std::vector<Corner> out;
    auto keep = [&](const Corner& c) { return above ? c.t >= limit : c.t <= limit; };
    for (std::size_t i = 0; i < in.size(); ++i) {
        const Corner& a = in[i];
        const Corner& b = in[(i + 1) % in.size()];
        if (keep(a)) out.push_back(a);
        if (keep(a) != keep(b)) {
            float k = (limit - a.t) / (b.t - a.t);
            out.push_back({a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.u + (b.u - a.u) * k, a.v + (b.v - a.v) * k, limit});
        }
    }
    return out;
}

float areaOf(const std::vector<Corner>& shape) {
    float sum = 0;
    for (std::size_t i = 0; i < shape.size(); ++i) {
        const Corner& a = shape[i];
        const Corner& b = shape[(i + 1) % shape.size()];
        sum += (a.x - shape[0].x) * (b.y - shape[0].y) - (b.x - shape[0].x) * (a.y - shape[0].y);
    }
    return std::abs(sum) / 2;
}

}  // namespace

struct Renderer::Impl {
    SDL_Renderer* renderer = nullptr;
    std::string error;
    std::unordered_map<GlyphKey, GlyphTexture, GlyphKeyHash> glyphs;

    std::unordered_map<CornerKey, SDL_Texture*, CornerKeyHash> corners;

    struct ShadowTexture {
        SDL_Texture* texture = nullptr;
        int width = 0;
        int height = 0;
    };

    std::map<std::array<int, 15>, ShadowTexture> shadows;
    const GradientLine* line = nullptr;

    void clearShadows() {
        for (auto& entry : shadows)
            if (entry.second.texture) SDL_DestroyTexture(entry.second.texture);
        shadows.clear();
    }

    void drawGradient(SDL_Texture* texture, float x0, float y0, float x1, float y1) {
        std::vector<Corner> area = {{x0, y0, 0, 0, 0}, {x1, y0, 1, 0, 0}, {x1, y1, 1, 1, 0}, {x0, y1, 0, 1, 0}};
        for (Corner& c : area) c.t = line->at(c.x, c.y);
        for (const Band& band : line->bands) {
            std::vector<Corner> part = cutPolygon(cutPolygon(area, band.from, true), band.to, false);
            if (part.size() < 3 || areaOf(part) < 0.001f) continue;
            std::vector<SDL_Vertex> points;
            std::vector<int> order;
            for (const Corner& c : part) {
                float k = std::clamp((c.t - band.from) / (band.to - band.from), 0.f, 1.f);
                const SDL_FColor& a = band.first;
                const SDL_FColor& b = band.last;
                SDL_FColor color{a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k, a.a + (b.a - a.a) * k};
                points.push_back({{c.x, c.y}, color, {c.u, c.v}});
            }
            for (int i = 2; i < static_cast<int>(points.size()); ++i) order.insert(order.end(), {0, i - 1, i});
            SDL_RenderGeometry(renderer, texture, points.data(), static_cast<int>(points.size()), order.data(), static_cast<int>(order.size()));
        }
    }

    struct ImageTexture {
        std::weak_ptr<const Image> image;
        SDL_Texture* texture = nullptr;
    };

    std::map<std::array<int, 4>, ImageTexture> images;
    std::map<std::array<int, 6>, std::vector<Span>> spans;

    void clearImages(bool all) {
        for (auto it = images.begin(); it != images.end();) {
            if (!all && !it->second.image.expired()) {
                ++it;
                continue;
            }
            if (it->second.texture) SDL_DestroyTexture(it->second.texture);
            it = images.erase(it);
        }
    }

    SDL_Texture* makeImage(const Image& image, int level, int across, int down) {
        int w = image.width;
        int h = image.height;
        std::vector<unsigned char> smaller;
        const unsigned char* from = image.pixels.data();
        for (int step = 0; step < level; ++step) {
            int nw = (w + 1) / 2;
            int nh = (h + 1) / 2;
            std::vector<unsigned char> next(static_cast<std::size_t>(nw) * static_cast<std::size_t>(nh) * 4);
            unsigned char* to = next.data();
            for (int y = 0; y < nh; ++y) {
                const unsigned char* a = from + static_cast<std::ptrdiff_t>(2 * y) * w * 4;
                const unsigned char* b = from + static_cast<std::ptrdiff_t>(std::min(2 * y + 1, h - 1)) * w * 4;
                for (int x = 0; x < nw; ++x) {
                    int l = 8 * x;
                    int r = std::min(2 * x + 1, w - 1) * 4;
                    for (int k = 0; k < 4; ++k) *to++ = static_cast<unsigned char>((a[l + k] + a[r + k] + b[l + k] + b[r + k] + 2) / 4);
                }
            }
            smaller = std::move(next);
            from = smaller.data();
            w = nw;
            h = nh;
        }
        SDL_Surface* surface = SDL_CreateSurface(w * across, h * down, SDL_PIXELFORMAT_RGBA32);
        if (!surface) return nullptr;
        std::size_t line_size = static_cast<std::size_t>(w) * 4;
        for (int y = 0; y < h * down; ++y)
            for (int x = 0; x < across; ++x)
                std::copy_n(from + static_cast<std::size_t>(y % h) * line_size, line_size,
                            static_cast<unsigned char*>(surface->pixels) + static_cast<std::ptrdiff_t>(y) * surface->pitch + static_cast<std::size_t>(x) * line_size);
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_DestroySurface(surface);
        if (texture) SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
        return texture;
    }

    void drawImage(const RectCommand& c) {
        const Image& image = *c.image;
        ImagePlace p = c.place;
        int left = static_cast<int>(std::floor(c.x + 0.5f));
        int top = static_cast<int>(std::floor(c.y + 0.5f));
        int width = static_cast<int>(std::floor(c.x + c.width + 0.5f)) - left;
        int height = static_cast<int>(std::floor(c.y + c.height + 0.5f)) - top;
        if (width <= 0 || height <= 0 || !(p.width > 0.01f) || !(p.height > 0.01f)) return;

        auto snap = [](float& at, float& size, float from, float room, bool repeat) {
            float end = at + size;
            bool starts = std::abs(at - from) < 1;
            bool ends = std::abs(end - from - room) < 1;
            if (repeat && !(starts && ends)) return;
            if (starts) at = from;
            if (ends) end = from + room;
            size = end - at;
        };
        snap(p.x, p.width, static_cast<float>(left), static_cast<float>(width), p.repeat_x);
        snap(p.y, p.height, static_cast<float>(top), static_cast<float>(height), p.repeat_y);

        int most = static_cast<int>(SDL_GetNumberProperty(SDL_GetRendererProperties(renderer), SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 0));
        if (most <= 0) most = 16384;
        int level = 0;
        int tw = image.width;
        int th = image.height;
        while ((tw > 1 || th > 1) && (tw > most || th > most || (static_cast<float>(tw) >= 2 * p.width && static_cast<float>(th) >= 2 * p.height))) {
            tw = (tw + 1) / 2;
            th = (th + 1) / 2;
            ++level;
        }
        auto copies = [&](bool repeat, float size, int pixels) {
            if (!repeat || size >= kMinTile) return 1;
            return std::clamp(static_cast<int>(std::ceil(kMinTile / size)), 1, std::max(1, std::min(most, 2048) / pixels));
        };
        int across = copies(p.repeat_x, p.width, tw);
        int down = copies(p.repeat_y, p.height, th);
        p.width *= static_cast<float>(across);
        p.height *= static_cast<float>(down);

        auto [found, added] = images.try_emplace({static_cast<int>(image.id), level, across, down});
        if (added) found->second = ImageTexture{c.image, makeImage(image, level, across, down)};
        SDL_Texture* texture = found->second.texture;
        if (!texture) return;

        int radius[4];
        fitRadii(c.shape.radius, width, height, radius);
        std::array<int, 6> key{width, height, radius[0], radius[1], radius[2], radius[3]};
        auto shape = spans.find(key);
        if (shape == spans.end()) {
            if (spans.size() >= kMaxSpans) spans.clear();
            shape = spans.emplace(key, makeSpans(width, height, radius)).first;
        }

        float x0 = static_cast<float>(left);
        float y0 = static_cast<float>(top);
        auto range = [](bool repeat, float at, float size, float from, float room, int& first, int& last) {
            first = repeat ? static_cast<int>(std::floor((from - at) / size)) : 0;
            last = repeat ? static_cast<int>(std::ceil((from + room - at) / size)) : 1;
        };
        int first_x = 0, last_x = 0, first_y = 0, last_y = 0;
        range(p.repeat_x, p.x, p.width, x0, static_cast<float>(width), first_x, last_x);
        range(p.repeat_y, p.y, p.height, y0, static_cast<float>(height), first_y, last_y);

        std::vector<SDL_Vertex> points;
        std::vector<int> order;
        auto flush = [&] {
            if (!order.empty()) SDL_RenderGeometry(renderer, texture, points.data(), static_cast<int>(points.size()), order.data(), static_cast<int>(order.size()));
            points.clear();
            order.clear();
        };
        for (int ty = first_y; ty < last_y; ++ty)
            for (int tx = first_x; tx < last_x; ++tx) {
                float px = p.x + static_cast<float>(tx) * p.width;
                float py = p.y + static_cast<float>(ty) * p.height;
                for (const Span& s : shape->second) {
                    float l = std::max(px, x0 + static_cast<float>(s.left));
                    float r = std::min(px + p.width, x0 + static_cast<float>(s.right));
                    float t = std::max(py, y0 + static_cast<float>(s.top));
                    float b = std::min(py + p.height, y0 + static_cast<float>(s.bottom));
                    if (r <= l || b <= t) continue;
                    float a = static_cast<float>(s.cover) / 255 * c.opacity;
                    SDL_FColor color{a, a, a, a};
                    auto part = [](float v, float from, float size) { return std::clamp((v - from) / size, 0.f, 1.f); };
                    float ul = part(l, px, p.width), ur = part(r, px, p.width), vt = part(t, py, p.height), vb = part(b, py, p.height);
                    int at = static_cast<int>(points.size());
                    points.insert(points.end(), {{{l, t}, color, {ul, vt}}, {{r, t}, color, {ur, vt}}, {{r, b}, color, {ur, vb}}, {{l, b}, color, {ul, vb}}});
                    order.insert(order.end(), {at, at + 1, at + 2, at, at + 2, at + 3});
                    if (points.size() > 40000) flush();
                }
            }
        flush();
    }

    void drawShadow(const RectCommand& c) {
        auto whole = [](float v) { return static_cast<int>(std::floor(v + 0.5f)); };
        int left = whole(c.x);
        int top = whole(c.y);
        int width = whole(c.x + c.width) - left;
        int height = whole(c.y + c.height) - top;
        int soft = whole(std::clamp(c.shadow.blur, 0.f, kMaxBlur));
        int spread = whole(std::clamp(c.shadow.spread, -kMaxOffset, kMaxOffset));
        int sx = whole(std::clamp(c.shadow.x, -kMaxOffset, kMaxOffset)) - spread;
        int sy = whole(std::clamp(c.shadow.y, -kMaxOffset, kMaxOffset)) - spread;
        int sw = width + 2 * spread;
        int sh = height + 2 * spread;
        if (width <= 0 || height <= 0 || sw <= 0 || sh <= 0) return;

        int inner[4];
        int outer[4];
        float wide[4];
        fitRadii(c.shape.radius, width, height, inner);
        for (int i = 0; i < 4; ++i) wide[i] = inner[i] > 0 ? static_cast<float>(std::max(0, inner[i] + spread)) : 0.f;
        fitRadii(wide, sw, sh, outer);

        int pad = soft > 0 ? soft * 3 / 2 + 2 : 0;
        int gx = sx - pad;
        int gy = sy - pad;
        int gw = sw + 2 * pad;
        int gh = sh + 2 * pad;
        int round_in = *std::max_element(inner, inner + 4);
        int round_out = *std::max_element(outer, outer + 4);
        int cut_left = std::max(2 * pad + round_out, round_in - gx) + 1;
        int cut_right = std::max(2 * pad + round_out, gx + gw - width + round_in) + 1;
        int cut_top = std::max(2 * pad + round_out, round_in - gy) + 1;
        int cut_bottom = std::max(2 * pad + round_out, gy + gh - height + round_in) + 1;
        bool stretch_x = gw > cut_left + cut_right + 1;
        bool stretch_y = gh > cut_top + cut_bottom + 1;
        int less_x = stretch_x ? gw - (cut_left + cut_right + 1) : 0;
        int less_y = stretch_y ? gh - (cut_top + cut_bottom + 1) : 0;
        int tw = gw - less_x;
        int th = gh - less_y;
        if (tw > kMaxShadowSize || th > kMaxShadowSize) return;

        std::array<int, 15> key{width - less_x, height - less_y, sx, sy, spread, soft, inner[0], inner[1], inner[2], inner[3], outer[0], outer[1], outer[2], outer[3], 0};
        auto found = shadows.find(key);
        if (found == shadows.end()) {
            if (shadows.size() >= kMaxShadows) clearShadows();
            std::vector<float> cover(static_cast<std::size_t>(tw) * static_cast<std::size_t>(th));
            for (int y = 0; y < th; ++y)
                for (int x = 0; x < tw; ++x)
                    cover[static_cast<std::size_t>(y) * static_cast<std::size_t>(tw) + static_cast<std::size_t>(x)] = boxCoverage(sw - less_x, sh - less_y, outer, x - pad, y - pad);
            blur(cover, tw, th, soft);
            SDL_Texture* made = mask(tw, th, [&](int x, int y) {
                float hidden = static_cast<float>(boxCoverage(width - less_x, height - less_y, inner, x + gx, y + gy)) / 255;
                float value = cover[static_cast<std::size_t>(y) * static_cast<std::size_t>(tw) + static_cast<std::size_t>(x)] * (1 - hidden);
                return static_cast<std::uint8_t>(std::clamp(value + 0.5f, 0.f, 255.f));
            });
            found = shadows.emplace(key, ShadowTexture{made, tw, th}).first;
        }
        SDL_Texture* texture = found->second.texture;
        if (!texture) return;
        SDL_SetTextureColorMod(texture, c.color.r, c.color.g, c.color.b);
        SDL_SetTextureAlphaMod(texture, c.color.a);

        int from_x[4] = {0, stretch_x ? cut_left : tw, stretch_x ? cut_left + 1 : tw, tw};
        int from_y[4] = {0, stretch_y ? cut_top : th, stretch_y ? cut_top + 1 : th, th};
        int to_x[4] = {0, from_x[1], from_x[2] + less_x, gw};
        int to_y[4] = {0, from_y[1], from_y[2] + less_y, gh};
        for (int y = 0; y < 3; ++y)
            for (int x = 0; x < 3; ++x) {
                if (from_x[x + 1] <= from_x[x] || from_y[y + 1] <= from_y[y]) continue;
                SDL_FRect src{static_cast<float>(from_x[x]), static_cast<float>(from_y[y]), static_cast<float>(from_x[x + 1] - from_x[x]), static_cast<float>(from_y[y + 1] - from_y[y])};
                SDL_FRect dst{static_cast<float>(left + gx + to_x[x]), static_cast<float>(top + gy + to_y[y]), static_cast<float>(to_x[x + 1] - to_x[x]),
                              static_cast<float>(to_y[y + 1] - to_y[y])};
                SDL_RenderTexture(renderer, texture, &src, &dst);
            }
    }

    template <class Alpha>
    SDL_Texture* mask(int width, int height, Alpha alpha) {
        SDL_Surface* surface = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
        if (!surface) return nullptr;
        for (int y = 0; y < height; ++y) {
            Uint8* row = static_cast<Uint8*>(surface->pixels) + static_cast<std::size_t>(y) * static_cast<std::size_t>(surface->pitch);
            for (int x = 0; x < width; ++x) {
                row[x * 4 + 0] = 255;
                row[x * 4 + 1] = 255;
                row[x * 4 + 2] = 255;
                row[x * 4 + 3] = alpha(x, y);
            }
        }
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
        if (texture) SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
        SDL_DestroySurface(surface);
        return texture;
    }

    void clearCorners() {
        for (auto& entry : corners)
            if (entry.second) SDL_DestroyTexture(entry.second);
        corners.clear();
    }

    void drawCorner(const CornerKey& key, int x, int y, int width, int height, Color color) {
        if (width <= 0 || height <= 0) return;
        auto found = corners.find(key);
        if (found == corners.end()) {
            if (corners.size() >= kMaxCorners) clearCorners();
            bool right = key.corner == 1 || key.corner == 2;
            bool bottom = key.corner >= 2;
            SDL_Texture* made =
                mask(width, height, [&](int px, int py) { return cornerCoverage(key, right ? width - 1 - px : px, bottom ? height - 1 - py : py); });
            found = corners.emplace(key, made).first;
        }
        if (!found->second) return;
        SDL_FRect dst{static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height)};
        if (line) {
            drawGradient(found->second, dst.x, dst.y, dst.x + dst.w, dst.y + dst.h);
            return;
        }
        SDL_SetTextureColorMod(found->second, color.r, color.g, color.b);
        SDL_SetTextureAlphaMod(found->second, color.a);
        SDL_RenderTexture(renderer, found->second, nullptr, &dst);
    }

    void fillRect(int left, int top, int right, int bottom) {
        if (right <= left || bottom <= top) return;
        SDL_FRect rect{static_cast<float>(left), static_cast<float>(top), static_cast<float>(right - left), static_cast<float>(bottom - top)};
        if (line)
            drawGradient(nullptr, rect.x, rect.y, rect.x + rect.w, rect.y + rect.h);
        else
            SDL_RenderFillRect(renderer, &rect);
    }

    void drawShape(const RectCommand& c) {
        int left = static_cast<int>(std::floor(c.x + 0.5f));
        int top = static_cast<int>(std::floor(c.y + 0.5f));
        int right = static_cast<int>(std::floor(c.x + c.width + 0.5f));
        int bottom = static_cast<int>(std::floor(c.y + c.height + 0.5f));
        int width = right - left;
        int height = bottom - top;
        if (width <= 0 || height <= 0) return;

        int radius[4];
        fitRadii(c.shape.radius, width, height, radius);

        if (!c.shape.outlined()) {
            for (int i = 0; i < 4; ++i)
                drawCorner({radius[i], kFilled, kFilled, i}, i == 1 || i == 2 ? right - radius[i] : left, i >= 2 ? bottom - radius[i] : top, radius[i], radius[i], c.color);
            int cuts[6] = {0, radius[0], radius[1], height - radius[2], height - radius[3], height};
            std::sort(cuts, cuts + 6);
            for (int i = 0; i < 5; ++i) {
                int from = cuts[i];
                int to = cuts[i + 1];
                int inset_left = from < radius[0] ? radius[0] : to > height - radius[3] ? radius[3] : 0;
                int inset_right = from < radius[1] ? radius[1] : to > height - radius[2] ? radius[2] : 0;
                fillRect(left + inset_left, top + from, right - inset_right, top + to);
            }
            return;
        }

        int border[4];
        for (int i = 0; i < 4; ++i) border[i] = std::clamp(static_cast<int>(std::lround(c.shape.border[i])), 0, i % 2 ? width : height);
        border[1] = std::min(border[1], width - border[3]);
        border[2] = std::min(border[2], height - border[0]);
        int tile_w[4];
        int tile_h[4];
        for (int i = 0; i < 4; ++i) {
            int bx = border[i == 1 || i == 2 ? 1 : 3];
            int by = border[i >= 2 ? 2 : 0];
            bool any = bx > 0 || by > 0;
            tile_w[i] = any ? std::max(radius[i], bx) : 0;
            tile_h[i] = any ? std::max(radius[i], by) : 0;
            drawCorner({radius[i], bx, by, i}, i == 1 || i == 2 ? right - tile_w[i] : left, i >= 2 ? bottom - tile_h[i] : top, tile_w[i], tile_h[i], c.color);
        }
        fillRect(left + tile_w[0], top, right - tile_w[1], top + border[0]);
        fillRect(right - border[1], top + tile_h[1], right, bottom - tile_h[2]);
        fillRect(left + tile_w[3], bottom - border[2], right - tile_w[2], bottom);
        fillRect(left, top + tile_h[0], left + border[3], bottom - tile_h[3]);
    }

    const GlyphTexture* glyph(const Font& font, int size, std::uint32_t codepoint) {
        GlyphKey key{font.id(), size, codepoint};
        auto found = glyphs.find(key);
        if (found != glyphs.end()) return &found->second;

        Font::Glyph g;
        if (!font.glyph(codepoint, size, g)) return nullptr;
        GlyphTexture t;
        t.width = g.width;
        t.height = g.height;
        t.xoff = g.xoff;
        t.yoff = g.yoff;
        t.advance = g.advance;
        if (g.width > 0 && g.height > 0) {
            t.texture = mask(g.width, g.height, [&](int x, int y) {
                return g.alpha[static_cast<std::size_t>(y) * static_cast<std::size_t>(g.width) + static_cast<std::size_t>(x)];
            });
        }
        return &glyphs.emplace(key, t).first->second;
    }

    void drawText(const TextCommand& t) {
        if (!t.font || !t.font->ok() || t.size <= 0) return;
        float baseline = t.y + t.font->ascent(t.size);
        float pen = t.x;
        for (std::size_t i = 0; i < t.text.size();) {
            const GlyphTexture* g = glyph(*t.font, t.size, nextCodepoint(t.text, i));
            if (!g) return;
            if (g->texture) {
                SDL_FRect dst{std::floor(pen + 0.5f) + static_cast<float>(g->xoff), std::floor(baseline + 0.5f) + static_cast<float>(g->yoff),
                              static_cast<float>(g->width), static_cast<float>(g->height)};
                SDL_SetTextureColorMod(g->texture, t.color.r, t.color.g, t.color.b);
                SDL_SetTextureAlphaMod(g->texture, t.color.a);
                SDL_RenderTexture(renderer, g->texture, nullptr, &dst);
                if (t.heavy) {
                    dst.x += std::max(1.f, std::round(static_cast<float>(t.size) / 24));
                    SDL_RenderTexture(renderer, g->texture, nullptr, &dst);
                }
            }
            pen += g->advance;
        }
    }
};

Renderer::Renderer(const Window& window) : impl_(std::make_unique<Impl>()) {
    if (!window.ok()) {
        impl_->error = "the window is not valid";
        return;
    }
    impl_->renderer = SDL_CreateRenderer(static_cast<SDL_Window*>(window.nativeHandle()), nullptr);
    if (!impl_->renderer) impl_->error = SDL_GetError();
}

Renderer::~Renderer() {
    impl_->clearCorners();
    impl_->clearShadows();
    impl_->clearImages(true);
    for (auto& entry : impl_->glyphs)
        if (entry.second.texture) SDL_DestroyTexture(entry.second.texture);
    if (impl_->renderer) SDL_DestroyRenderer(impl_->renderer);
}

bool Renderer::ok() const { return impl_->renderer != nullptr; }

const std::string& Renderer::error() const { return impl_->error; }

void Renderer::fill(int r, int g, int b, int a) {
    if (!impl_->renderer) return;
    auto byte = [](int v) { return static_cast<Uint8>(std::clamp(v, 0, 255)); };
    SDL_SetRenderDrawColor(impl_->renderer, byte(r), byte(g), byte(b), byte(a));
    SDL_RenderClear(impl_->renderer);
}

void Renderer::draw(const DrawList& list) {
    if (!impl_->renderer) return;
    impl_->clearImages(false);
    SDL_SetRenderDrawBlendMode(impl_->renderer, SDL_BLENDMODE_BLEND);
    int clip = -1;
    for (const DrawItem& item : list.items()) {
        if (item.clip != clip) {
            clip = item.clip;
            if (clip < 0) {
                SDL_SetRenderClipRect(impl_->renderer, nullptr);
            } else {
                const ClipRect& c = list.clips()[static_cast<std::size_t>(clip)];
                int x = static_cast<int>(std::floor(c.x));
                int y = static_cast<int>(std::floor(c.y));
                SDL_Rect area{x, y, static_cast<int>(std::ceil(c.x + c.width)) - x, static_cast<int>(std::ceil(c.y + c.height)) - y};
                SDL_SetRenderClipRect(impl_->renderer, &area);
            }
        }
        if (clip >= 0 && (item.is_text || !list.rects()[item.index].is_shadow)) {
            const ClipRect& c = list.clips()[static_cast<std::size_t>(clip)];
            float y = item.is_text ? list.texts()[item.index].y : list.rects()[item.index].y;
            float height = item.is_text ? 2 * static_cast<float>(list.texts()[item.index].size) : list.rects()[item.index].height;
            if (y >= c.y + c.height + 1 || y + height < c.y - 1) continue;
        }
        if (item.is_text) {
            impl_->drawText(list.texts()[item.index]);
        } else {
            const RectCommand& r = list.rects()[item.index];
            SDL_SetRenderDrawColor(impl_->renderer, r.color.r, r.color.g, r.color.b, r.color.a);
            if (r.is_shadow) {
                impl_->drawShadow(r);
            } else if (r.image) {
                impl_->drawImage(r);
            } else if (r.gradient) {
                GradientLine line = makeLine(*r.gradient, r.x, r.y, r.width, r.height, r.opacity);
                impl_->line = &line;
                impl_->drawShape(r);
                impl_->line = nullptr;
            } else if (r.shape.rounded() || r.shape.outlined()) {
                impl_->drawShape(r);
            } else {
                SDL_FRect rect{r.x, r.y, r.width, r.height};
                SDL_RenderFillRect(impl_->renderer, &rect);
            }
        }
    }
    if (clip >= 0) SDL_SetRenderClipRect(impl_->renderer, nullptr);
}

Color Renderer::pixel(int x, int y) const {
    Color c{0, 0, 0, 0};
    if (!impl_->renderer) return c;
    SDL_Rect area{x, y, 1, 1};
    SDL_Surface* surface = SDL_RenderReadPixels(impl_->renderer, &area);
    if (!surface) return c;
    SDL_ReadSurfacePixel(surface, 0, 0, &c.r, &c.g, &c.b, &c.a);
    SDL_DestroySurface(surface);
    return c;
}

void Renderer::show() {
    if (impl_->renderer) SDL_RenderPresent(impl_->renderer);
}

}  // namespace cx::gui
