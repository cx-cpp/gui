#include "cx/gui/backend/sdl3.h"

#include <algorithm>

namespace cx::gui {

struct Window::Impl {
    SDL_Window* window = nullptr;
    bool video = false;
    std::string error;
};

Window::Window(const char* title, int width, int height, const WindowOptions& o) : impl_(std::make_unique<Impl>()) {
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        impl_->error = SDL_GetError();
        return;
    }
    impl_->video = true;
    SDL_WindowFlags flags = 0;
    if (o.resizable) flags |= SDL_WINDOW_RESIZABLE;
    if (o.high_dpi) flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (o.fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
    if (o.borderless) flags |= SDL_WINDOW_BORDERLESS;
    if (o.maximized) flags |= SDL_WINDOW_MAXIMIZED;
    if (o.always_on_top) flags |= SDL_WINDOW_ALWAYS_ON_TOP;
    if (o.transparent) flags |= SDL_WINDOW_TRANSPARENT;
    impl_->window = SDL_CreateWindow(title ? title : "", width, height, flags);
    if (!impl_->window) impl_->error = SDL_GetError();
}

Window::~Window() {
    if (impl_->window) SDL_DestroyWindow(impl_->window);
    if (impl_->video) SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool Window::ok() const { return impl_->window != nullptr; }
const std::string& Window::error() const { return impl_->error; }
void* Window::handle() const { return impl_->window; }

void Window::setPosition(int x, int y) {
    if (impl_->window) SDL_SetWindowPosition(impl_->window, x, y);
}

void Window::setMinSize(int width, int height) {
    if (impl_->window) SDL_SetWindowMinimumSize(impl_->window, width, height);
}

}  // namespace cx::gui

namespace cx::gui::sdl {

struct Renderer::Impl {
    SDL_Renderer* renderer = nullptr;
    std::string error;
};

Renderer::Renderer(const Window& window, const char* driver) : impl_(std::make_unique<Impl>()) {
    if (!window.ok()) {
        impl_->error = "the window is not valid";
        return;
    }
    impl_->renderer = SDL_CreateRenderer(static_cast<SDL_Window*>(window.handle()), driver);
    if (!impl_->renderer) impl_->error = SDL_GetError();
}

Renderer::~Renderer() {
    if (impl_->renderer) SDL_DestroyRenderer(impl_->renderer);
}

bool Renderer::ok() const { return impl_->renderer != nullptr; }
const std::string& Renderer::error() const { return impl_->error; }
void* Renderer::handle() const { return impl_->renderer; }

void Renderer::fill(int r, int g, int b, int a) {
    if (!impl_->renderer) return;
    SDL_SetRenderDrawColor(impl_->renderer, static_cast<Uint8>(std::clamp(r, 0, 255)), static_cast<Uint8>(std::clamp(g, 0, 255)),
                           static_cast<Uint8>(std::clamp(b, 0, 255)), static_cast<Uint8>(std::clamp(a, 0, 255)));
    SDL_RenderClear(impl_->renderer);
}

void Renderer::show() {
    if (impl_->renderer) SDL_RenderPresent(impl_->renderer);
}

SDL_Renderer* sdlRenderer(const Renderer& renderer) { return static_cast<SDL_Renderer*>(renderer.handle()); }

SDL_Window* sdlWindow(const Window& window) { return static_cast<SDL_Window*>(window.handle()); }

Backend::Backend(SDL_Window* window, SDL_Renderer* renderer) : window_(window), renderer_(renderer) {
    last_ticks_ = SDL_GetPerformanceCounter();
    SDL_StopTextInput(window_);  // started on demand while a text field has focus
    cursors_[(int)Cursor::Arrow] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT);
    cursors_[(int)Cursor::IBeam] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_TEXT);
    cursors_[(int)Cursor::ResizeEW] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_EW_RESIZE);
    cursors_[(int)Cursor::ResizeNS] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NS_RESIZE);
    cursors_[(int)Cursor::ResizeNWSE] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NWSE_RESIZE);
}

Backend::~Backend() {
    if (atlas_tex_) SDL_DestroyTexture(atlas_tex_);
    SDL_SetCursor(SDL_GetDefaultCursor());
    for (SDL_Cursor* c : cursors_)
        if (c) SDL_DestroyCursor(c);
}

static bool mapKey(SDL_Keycode k, bool shortcut, Key& out) {
    if (shortcut) {  // Ctrl/Cmd + letter
        switch (k) {
            case SDLK_A: out = Key::A; return true;
            case SDLK_C: out = Key::C; return true;
            case SDLK_V: out = Key::V; return true;
            case SDLK_X: out = Key::X; return true;
            case SDLK_Z: out = Key::Z; return true;
            case SDLK_Y: out = Key::Y; return true;
            default: break;
        }
    }
    switch (k) {
        case SDLK_UP: out = Key::Up; return true;
        case SDLK_DOWN: out = Key::Down; return true;
        case SDLK_BACKSPACE: out = Key::Backspace; return true;
        case SDLK_DELETE: out = Key::Delete; return true;
        case SDLK_LEFT: out = Key::Left; return true;
        case SDLK_RIGHT: out = Key::Right; return true;
        case SDLK_HOME: out = Key::Home; return true;
        case SDLK_END: out = Key::End; return true;
        case SDLK_RETURN:
        case SDLK_KP_ENTER: out = Key::Enter; return true;
        case SDLK_ESCAPE: out = Key::Escape; return true;
        case SDLK_TAB: out = Key::Tab; return true;
        default: return false;
    }
}

static void updateModifiers(IO& io) {
    SDL_Keymod m = SDL_GetModState();
    io.shift = (m & SDL_KMOD_SHIFT) != 0;
    io.ctrl = (m & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) != 0;  // Cmd on macOS
}

bool Backend::processEvent(Context& ui, const SDL_Event& e) {
    IO& io = ui.io;
    updateModifiers(io);
    switch (e.type) {
        case SDL_EVENT_MOUSE_MOTION:
            io.mouse_pos = {e.motion.x, e.motion.y};
            return ui.wantCaptureMouse();
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            bool down = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
            io.mouse_pos = {e.button.x, e.button.y};
            if (e.button.button == SDL_BUTTON_LEFT) io.mouse_down[0] = down;
            if (e.button.button == SDL_BUTTON_RIGHT) io.mouse_down[1] = down;
            if (e.button.button == SDL_BUTTON_MIDDLE) io.mouse_down[2] = down;
            return ui.wantCaptureMouse();
        }
        case SDL_EVENT_MOUSE_WHEEL:
            io.mouse_wheel += e.wheel.y;
            io.mouse_wheel_x += e.wheel.x;
            return ui.wantCaptureMouse();
        case SDL_EVENT_TEXT_INPUT:
            io.addUtf8(e.text.text ? e.text.text : "");  // the committed text replaces whatever was being composed
            io.composition.clear();
            return ui.wantCaptureKeyboard();
        case SDL_EVENT_TEXT_EDITING:  // IME preedit: shown inline by the focused text field
            io.setComposition(e.edit.text ? e.edit.text : "", e.edit.start);
            return ui.wantCaptureKeyboard();
        case SDL_EVENT_KEY_DOWN: {  // includes key repeat
            Key k;
            if (mapKey(e.key.key, io.ctrl, k)) io.addKey(k);
            ctrl_latch_ |= io.ctrl;
            shift_latch_ |= io.shift;
            return ui.wantCaptureKeyboard();
        }
        case SDL_EVENT_WINDOW_MOUSE_LEAVE:
            io.mouse_pos = {-1e6f, -1e6f};
            return false;
        default:
            return false;
    }
}

Events Backend::pollEvents(Context& ui) {
    Events events;
    for (SDL_Event e; SDL_PollEvent(&e);) {
        if (e.type == SDL_EVENT_QUIT) events.close_ = true;
        processEvent(ui, e);
    }
    return events;
}

void Backend::sync(Context& ui) {
    updateModifiers(ui.io);
    ui.io.ctrl |= ctrl_latch_;
    ui.io.shift |= shift_latch_;
    ctrl_latch_ = shift_latch_ = false;
    if (!ui.io.clipboard_get) {
        ui.io.clipboard_get = [] {
            char* t = SDL_GetClipboardText();
            std::string s = t ? t : "";
            SDL_free(t);
            return s;
        };
        ui.io.clipboard_set = [](const std::string& s) { SDL_SetClipboardText(s.c_str()); };
    }
    int w, h, ow, oh;
    SDL_GetWindowSize(window_, &w, &h);
    framebufferSize(ow, oh);
    ui.io.display_size = {(float)w, (float)h};
    // HiDPI: draw in window coordinates, let SDL scale to the framebuffer.
    // (Glyphs are rasterised at 1x, so text is soft on HiDPI. Per-monitor font scaling is a TODO.)
    if (renderer_) SDL_SetRenderScale(renderer_, w > 0 ? (float)ow / (float)w : 1.f, h > 0 ? (float)oh / (float)h : 1.f);
    uint64_t now = SDL_GetPerformanceCounter();
    double dt = (double)(now - last_ticks_) / (double)SDL_GetPerformanceFrequency();
    last_ticks_ = now;
    ui.io.dt = (float)std::clamp(dt, 1.0 / 1000.0, 0.1);
}

void Backend::framebufferSize(int& w, int& h) const {
    if (renderer_) SDL_GetCurrentRenderOutputSize(renderer_, &w, &h);
    else SDL_GetWindowSizeInPixels(window_, &w, &h);
}

void Backend::uploadAtlas(FontAtlas& atlas) {
    if (atlas_tex_ && atlas_version_ == atlas.version()) return;
    int w = atlas.width(), h = atlas.height();
    if (!atlas_tex_) {
        atlas_tex_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
        SDL_SetTextureBlendMode(atlas_tex_, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(atlas_tex_, SDL_SCALEMODE_NEAREST);
    }
    std::vector<uint32_t> rgba((size_t)w * h);
    const uint8_t* a8 = atlas.pixels();
    for (size_t i = 0; i < rgba.size(); ++i) rgba[i] = 0x00FFFFFFu | ((uint32_t)a8[i] << 24);
    SDL_UpdateTexture(atlas_tex_, nullptr, rgba.data(), w * 4);
    atlas_version_ = atlas.version();
}

void Backend::draw(Context& ui) {
    const DrawData& d = finishFrame(ui);
    if (!renderer_) return;
    if (d.vtx.empty()) return;
    uploadAtlas(ui.fonts);
    // DrawVert::col is 0xAABBGGRR (bytes R, G, B, A in memory); SDL3 takes float colours.
    colors_.resize(d.vtx.size());
    for (size_t i = 0; i < d.vtx.size(); ++i) {
        uint32_t c = d.vtx[i].col;
        colors_[i] = {(float)(c & 0xFF) / 255.f, (float)((c >> 8) & 0xFF) / 255.f, (float)((c >> 16) & 0xFF) / 255.f,
                      (float)((c >> 24) & 0xFF) / 255.f};
    }
    const DrawVert* v = d.vtx.data();
    for (const DrawCmd& c : d.cmds) {
        SDL_Rect clip{(int)c.clip.min.x, (int)c.clip.min.y, (int)(c.clip.max.x - c.clip.min.x + 0.5f), (int)(c.clip.max.y - c.clip.min.y + 0.5f)};
        SDL_SetRenderClipRect(renderer_, &clip);
        SDL_RenderGeometryRaw(renderer_, atlas_tex_, &v->pos.x, sizeof(DrawVert), colors_.data(), sizeof(SDL_FColor), &v->uv.x,
                              sizeof(DrawVert), (int)d.vtx.size(), d.idx.data() + c.idx_offset, (int)c.idx_count,
                              (int)sizeof(uint32_t));
    }
    SDL_SetRenderClipRect(renderer_, nullptr);
}

const DrawData& Backend::finishFrame(Context& ui) {
    const DrawData& d = ui.render();
    if (ui.cursor() != cursor_ || !SDL_GetCursor()) {
        cursor_ = ui.cursor();
        if (cursors_[(int)cursor_]) SDL_SetCursor(cursors_[(int)cursor_]);
    }
    // Text input / IME: on while a text field has focus, with the candidate window next to the caret.
    if (ui.wantTextInput()) {
        if (!SDL_TextInputActive(window_)) SDL_StartTextInput(window_);
        Rect c = ui.imeRect();
        SDL_Rect rc{(int)c.min.x, (int)c.min.y, (int)c.width(), (int)c.height()};
        SDL_SetTextInputArea(window_, &rc, 0);
    } else if (SDL_TextInputActive(window_)) {
        SDL_StopTextInput(window_);
    }
    return d;
}

}  // namespace cx::gui::sdl
