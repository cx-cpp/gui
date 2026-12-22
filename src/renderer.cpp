#include "cx/gui/renderer.hpp"

#include <SDL3/SDL.h>

#include <algorithm>

namespace cx::gui {

struct Renderer::Impl {
    SDL_Renderer* renderer = nullptr;
    std::string error;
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
    for (const RectCommand& r : list.rects()) {
        SDL_SetRenderDrawColor(impl_->renderer, r.color.r, r.color.g, r.color.b, r.color.a);
        SDL_FRect rect{r.x, r.y, r.width, r.height};
        SDL_RenderFillRect(impl_->renderer, &rect);
    }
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
