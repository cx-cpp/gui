#include "cx/gui/renderer.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <unordered_map>

#include "cx/gui/font.hpp"
#include "utf8.hpp"

namespace cx::gui {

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

}  // namespace

struct Renderer::Impl {
    SDL_Renderer* renderer = nullptr;
    std::string error;
    std::unordered_map<GlyphKey, GlyphTexture, GlyphKeyHash> glyphs;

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
            SDL_Surface* surface = SDL_CreateSurface(g.width, g.height, SDL_PIXELFORMAT_RGBA32);
            if (surface) {
                for (int y = 0; y < g.height; ++y) {
                    Uint8* row = static_cast<Uint8*>(surface->pixels) + static_cast<std::size_t>(y) * static_cast<std::size_t>(surface->pitch);
                    for (int x = 0; x < g.width; ++x) {
                        row[x * 4 + 0] = 255;
                        row[x * 4 + 1] = 255;
                        row[x * 4 + 2] = 255;
                        row[x * 4 + 3] = g.alpha[static_cast<std::size_t>(y) * static_cast<std::size_t>(g.width) + static_cast<std::size_t>(x)];
                    }
                }
                t.texture = SDL_CreateTextureFromSurface(renderer, surface);
                if (t.texture) SDL_SetTextureBlendMode(t.texture, SDL_BLENDMODE_BLEND);
                SDL_DestroySurface(surface);
            }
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
        if (clip >= 0) {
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
            SDL_FRect rect{r.x, r.y, r.width, r.height};
            SDL_RenderFillRect(impl_->renderer, &rect);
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
