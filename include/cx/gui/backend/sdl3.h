#pragma once
// SDL3 platform backend (events, cursors, IME, clipboard, timing) plus an optional SDL_Renderer drawer.
// Same interface as the SDL2 backend (cx/gui/backend/sdl2.h), so switching is a namespace change.
//  - With an SDL_Renderer: draw() draws on whatever GPU API SDL picks.
//  - With only a window (e.g. an SDL_WINDOW_OPENGL window): pass renderer = nullptr, call finishFrame() and
//    draw the returned DrawData yourself, e.g. with cx::gui::gl::Renderer.
#include <SDL3/SDL.h>

#include <vector>

#include "cx/gui/context.h"
#include "cx/gui/renderer.h"
#include "cx/gui/window.h"

namespace cx::gui::sdl {

// The SDL_Window* of a cx::gui::Window.
SDL_Window* sdlWindow(const Window& window);
// The SDL_Renderer* of a cx::gui::sdl::Renderer.
SDL_Renderer* sdlRenderer(const Renderer& renderer);

// What pollEvents() found this frame.
class Events {
public:
    bool close() const { return close_; }  // true once the user asks to close the window

private:
    friend class Backend;
    bool close_ = false;
};

class Backend {
public:
    Backend(SDL_Window* window, SDL_Renderer* renderer = nullptr);
    Backend(const Window& window, SDL_Renderer* renderer = nullptr) : Backend(sdlWindow(window), renderer) {}
    Backend(const Window& window, const Renderer& renderer) : Backend(sdlWindow(window), sdlRenderer(renderer)) {}
    ~Backend();
    Backend(const Backend&) = delete;
    Backend& operator=(const Backend&) = delete;

    // Feed every SDL event. Returns true when the UI wants it (mouse over a window,
    // dragging a widget, or a text field has focus), so the app can skip its own handling.
    bool processEvent(Context& ui, const SDL_Event& e);
    // Takes every pending SDL event and feeds it to the UI like processEvent(). Call it once per frame.
    Events pollEvents(Context& ui);
    // Call right before ui.newFrame(): reads the display size, Shift/Ctrl, clipboard and delta time into ui.io.
    void sync(Context& ui);
    // Call after building the UI; draws on top of whatever is in the renderer (needs an SDL_Renderer).
    void draw(Context& ui);
    // Ends the frame without drawing: builds the DrawData and applies the mouse cursor and the text input / IME
    // state. Use it when you draw the data yourself. Window size in pixels (for the GL viewport) is in framebufferSize().
    const DrawData& finishFrame(Context& ui);
    // Size of the drawable area in pixels (differs from the window size on HiDPI screens).
    void framebufferSize(int& w, int& h) const;

private:
    void uploadAtlas(FontAtlas& atlas);

    SDL_Window* window_;
    SDL_Renderer* renderer_;
    SDL_Texture* atlas_tex_ = nullptr;
    SDL_Cursor* cursors_[5] = {};
    Cursor cursor_ = Cursor::Arrow;
    uint32_t atlas_version_ = 0;
    uint64_t last_ticks_ = 0;
    // SDL3 wants float colours; the DrawData has 8-bit RGBA, converted here once per frame.
    std::vector<SDL_FColor> colors_;
    // Shift/Ctrl held when a key event arrived: kept until the next frame, so a quick Ctrl+Z that is released
    // before the frame starts still counts as a shortcut.
    bool ctrl_latch_ = false, shift_latch_ = false;
};

}  // namespace cx::gui::sdl
