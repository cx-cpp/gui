#include "cx/gui/window.hpp"

#include <SDL3/SDL.h>

namespace cx::gui {

namespace {

Key toKey(SDL_Keycode k) {
    switch (k) {
        case SDLK_ESCAPE: return Key::Escape;
        case SDLK_RETURN:
        case SDLK_KP_ENTER: return Key::Enter;
        case SDLK_TAB: return Key::Tab;
        case SDLK_BACKSPACE: return Key::Backspace;
        case SDLK_DELETE: return Key::Delete;
        case SDLK_LEFT: return Key::Left;
        case SDLK_RIGHT: return Key::Right;
        case SDLK_UP: return Key::Up;
        case SDLK_DOWN: return Key::Down;
        case SDLK_HOME: return Key::Home;
        case SDLK_END: return Key::End;
        case SDLK_A: return Key::A;
        case SDLK_C: return Key::C;
        case SDLK_V: return Key::V;
        case SDLK_X: return Key::X;
        case SDLK_Y: return Key::Y;
        case SDLK_Z: return Key::Z;
        default: return Key::None;
    }
}

MouseButton toButton(Uint8 b) {
    if (b == SDL_BUTTON_LEFT) return MouseButton::Left;
    if (b == SDL_BUTTON_MIDDLE) return MouseButton::Middle;
    if (b == SDL_BUTTON_RIGHT) return MouseButton::Right;
    return MouseButton::None;
}

bool convert(const SDL_Event& s, Event& e) {
    e = Event{};
    SDL_Keymod mod = SDL_GetModState();
    e.shift = (mod & SDL_KMOD_SHIFT) != 0;
    e.ctrl = (mod & SDL_KMOD_CTRL) != 0;
    e.alt = (mod & SDL_KMOD_ALT) != 0;
#ifdef __APPLE__
    if (mod & SDL_KMOD_GUI) e.ctrl = true;
#endif
    switch (s.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            e.type = EventType::Close;
            return true;
        case SDL_EVENT_WINDOW_EXPOSED:
            e.type = EventType::Expose;
            return true;
        case SDL_EVENT_WINDOW_MOUSE_LEAVE:
            e.type = EventType::MouseLeave;
            return true;
        case SDL_EVENT_WINDOW_RESIZED:
            e.type = EventType::Resize;
            e.width = s.window.data1;
            e.height = s.window.data2;
            return true;
        case SDL_EVENT_MOUSE_MOTION:
            e.type = EventType::MouseMove;
            e.x = s.motion.x;
            e.y = s.motion.y;
            e.dx = s.motion.xrel;
            e.dy = s.motion.yrel;
            return true;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            e.type = s.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? EventType::MouseDown : EventType::MouseUp;
            e.button = toButton(s.button.button);
            e.x = s.button.x;
            e.y = s.button.y;
            return true;
        case SDL_EVENT_MOUSE_WHEEL:
            e.type = EventType::MouseWheel;
            e.dx = s.wheel.x;
            e.dy = s.wheel.y;
            e.x = s.wheel.mouse_x;
            e.y = s.wheel.mouse_y;
            return true;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            e.key = toKey(s.key.key);
            if (e.key == Key::None) return false;
            e.type = s.type == SDL_EVENT_KEY_DOWN ? EventType::KeyDown : EventType::KeyUp;
            return true;
        case SDL_EVENT_TEXT_INPUT:
            e.type = EventType::Text;
            e.text = s.text.text ? s.text.text : "";
            return true;
        default:
            return false;
    }
}

}  // namespace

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
    else SDL_StartTextInput(impl_->window);
}

Window::~Window() {
    if (impl_->window) {
        SDL_StopTextInput(impl_->window);
        SDL_DestroyWindow(impl_->window);
    }
    if (impl_->video) SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool Window::ok() const { return impl_->window != nullptr; }

const std::string& Window::error() const { return impl_->error; }

void* Window::nativeHandle() const { return impl_->window; }

Size Window::size() const {
    Size s;
    if (impl_->window) SDL_GetWindowSize(impl_->window, &s.width, &s.height);
    return s;
}

void Window::waitClose() {
    if (!impl_->window) return;
    for (SDL_Event e; SDL_WaitEvent(&e);)
        if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) return;
}

bool Window::waitEvent(Event& e) {
    if (!impl_->window) return false;
    for (SDL_Event s; SDL_WaitEvent(&s);)
        if (convert(s, e)) return true;
    return false;
}

bool Window::pollEvent(Event& e) {
    if (!impl_->window) return false;
    SDL_PumpEvents();
    for (SDL_Event s; SDL_PeepEvents(&s, 1, SDL_GETEVENT, SDL_EVENT_FIRST, SDL_EVENT_LAST) == 1;)
        if (convert(s, e)) return true;
    return false;
}

}  // namespace cx::gui
