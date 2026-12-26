#include "cx/gui/window.hpp"

#include "cx/gui/ui.hpp"

#include <SDL3/SDL.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <dwmapi.h>
#endif

#include <algorithm>
#include <cstdio>
#include <map>
#include <utility>
#include <vector>

namespace cx::gui {

using namespace detail;

namespace {

struct DialogRequest {
    std::vector<std::string> names;
    std::vector<std::string> patterns;
    std::vector<SDL_DialogFileFilter> filters;
    std::string location;
    std::function<void(std::vector<std::string>)> done;
    std::vector<std::string> result;
    SDL_WindowID window = 0;
};

Uint32 dialogEvent() {
    static Uint32 type = SDL_RegisterEvents(1);
    return type;
}

constexpr Sint32 kPostCode = 0x63786770;

Uint32 postEvent() {
    static Uint32 type = SDL_RegisterEvents(1);
    return type;
}

bool isPost(const SDL_Event& s) { return s.type == postEvent() && s.user.code == kPostCode; }

void SDLCALL dialogDone(void* data, const char* const* files, int) {
    auto* request = static_cast<DialogRequest*>(data);
    if (files)
        for (const char* const* f = files; *f; ++f) request->result.emplace_back(*f);
    SDL_Event e{};
    e.type = dialogEvent();
    e.user.data1 = request;
    if (!SDL_PushEvent(&e)) delete request;
}

std::string cleanPattern(const std::string& pattern) {
    std::string out;
    std::string part;
    auto flush = [&] {
        std::size_t start = part.find_first_not_of(" *.");
        std::size_t end = part.find_last_not_of(' ');
        std::string item = start == std::string::npos ? (part.find('*') != std::string::npos ? "*" : "") : part.substr(start, end - start + 1);
        if (!item.empty()) out += (out.empty() ? "" : ";") + item;
        part.clear();
    };
    for (char c : pattern) {
        if (c == ';' || c == ',')
            flush();
        else
            part += c;
    }
    flush();
    return out.empty() ? "*" : out;
}

Key toKey(SDL_Keycode k) {
    auto offset = [k](SDL_Keycode first, Key key) { return static_cast<Key>(static_cast<int>(key) + static_cast<int>(k - first)); };
    if (k >= SDLK_A && k <= SDLK_Z) return offset(SDLK_A, Key::A);
    if (k >= SDLK_0 && k <= SDLK_9) return offset(SDLK_0, Key::Num0);
    if (k >= SDLK_F1 && k <= SDLK_F12) return offset(SDLK_F1, Key::F1);
    if (k == SDLK_APPLICATION) return Key::Menu;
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
        case SDLK_PAGEUP: return Key::PageUp;
        case SDLK_PAGEDOWN: return Key::PageDown;
        case SDLK_INSERT: return Key::Insert;
        case SDLK_SPACE: return Key::Space;
        case SDLK_MINUS:
        case SDLK_KP_MINUS: return Key::Minus;
        case SDLK_PLUS:
        case SDLK_KP_PLUS: return Key::Plus;
        case SDLK_EQUALS: return Key::Equal;
        case SDLK_COMMA: return Key::Comma;
        case SDLK_PERIOD: return Key::Period;
        case SDLK_SLASH: return Key::Slash;
        case SDLK_LALT: return Key::Alt;
        default: return Key::None;
    }
}

MouseButton toButton(Uint8 b) {
    if (b == SDL_BUTTON_LEFT) return MouseButton::Left;
    if (b == SDL_BUTTON_MIDDLE) return MouseButton::Middle;
    if (b == SDL_BUTTON_RIGHT) return MouseButton::Right;
    return MouseButton::None;
}

SDL_WindowID windowOf(const SDL_Event& s) {
    if (isPost(s)) return s.user.windowID;
    if (s.type >= SDL_EVENT_WINDOW_FIRST && s.type <= SDL_EVENT_WINDOW_LAST) return s.window.windowID;
    switch (s.type) {
        case SDL_EVENT_MOUSE_MOTION: return s.motion.windowID;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: return s.button.windowID;
        case SDL_EVENT_MOUSE_WHEEL: return s.wheel.windowID;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: return s.key.windowID;
        case SDL_EVENT_TEXT_INPUT: return s.text.windowID;
        case SDL_EVENT_TEXT_EDITING: return s.edit.windowID;
        case SDL_EVENT_DROP_BEGIN:
        case SDL_EVENT_DROP_FILE:
        case SDL_EVENT_DROP_TEXT:
        case SDL_EVENT_DROP_POSITION:
        case SDL_EVENT_DROP_COMPLETE: return s.drop.windowID;
        default: return 0;
    }
}

constexpr const char* kImplProperty = "cx.gui.window";

void rememberNormal(SDL_WindowID id);

int& themeCache() {
    static int theme = -1;
    return theme;
}

std::map<SDL_WindowID, std::vector<std::string>>& dropped() {
    static std::map<SDL_WindowID, std::vector<std::string>> files;
    return files;
}

bool convert(const SDL_Event& s, Event& e) {
    e = Event{};
    bool is_key = s.type == SDL_EVENT_KEY_DOWN || s.type == SDL_EVENT_KEY_UP;
    SDL_Keymod mod = is_key ? s.key.mod : SDL_GetModState();
    e.shift = (mod & SDL_KMOD_SHIFT) != 0;
    e.ctrl = (mod & SDL_KMOD_CTRL) != 0;
    e.alt = (mod & SDL_KMOD_ALT) != 0;
#ifdef __APPLE__
    if (mod & SDL_KMOD_GUI) e.ctrl = true;
#endif
    if (s.type == dialogEvent() && s.user.data1) {
        auto* request = static_cast<DialogRequest*>(s.user.data1);
        if (request->done) request->done(std::move(request->result));
        delete request;
        e.type = EventType::Expose;
        return true;
    }
    if (s.type == SDL_EVENT_WINDOW_MOVED || s.type == SDL_EVENT_WINDOW_RESIZED || s.type == SDL_EVENT_WINDOW_RESTORED) rememberNormal(s.window.windowID);
    if (s.type == SDL_EVENT_SYSTEM_THEME_CHANGED) {
        themeCache() = -1;
        e.type = EventType::Expose;
        return true;
    }
    if (isPost(s)) {
        e.type = EventType::Expose;
        return true;
    }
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
            e.clicks = s.button.clicks;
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
            e.repeat = s.key.repeat;
            e.type = s.type == SDL_EVENT_KEY_DOWN ? EventType::KeyDown : EventType::KeyUp;
            return true;
        case SDL_EVENT_TEXT_INPUT:
            e.type = EventType::Text;
            e.text = s.text.text ? s.text.text : "";
            return true;
        case SDL_EVENT_TEXT_EDITING:
            e.type = EventType::Compose;
            e.text = s.edit.text ? s.edit.text : "";
            return true;
        case SDL_EVENT_DROP_BEGIN:
            dropped()[s.drop.windowID].clear();
            return false;
        case SDL_EVENT_DROP_FILE:
            if (s.drop.data) dropped()[s.drop.windowID].emplace_back(s.drop.data);
            return false;
        case SDL_EVENT_DROP_COMPLETE: {
            auto found = dropped().find(s.drop.windowID);
            if (found == dropped().end()) return false;
            e.files = std::move(found->second);
            dropped().erase(found);
            if (e.files.empty()) return false;
            e.type = EventType::Drop;
            e.x = s.drop.x;
            e.y = s.drop.y;
            return true;
        }
        default:
            return false;
    }
}

}  // namespace

namespace {

void rememberNormal(SDL_WindowID id) {
    SDL_Window* window = SDL_GetWindowFromID(id);
    if (!window) return;
    auto* rect = static_cast<SDL_Rect*>(SDL_GetPointerProperty(SDL_GetWindowProperties(window), kImplProperty, nullptr));
    if (!rect || (SDL_GetWindowFlags(window) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED | SDL_WINDOW_FULLSCREEN))) return;
    SDL_GetWindowPosition(window, &rect->x, &rect->y);
    SDL_GetWindowSize(window, &rect->w, &rect->h);
}

bool visibleOn(const SDL_Rect& r, const SDL_Rect& area) {
    int left = std::max(r.x, area.x);
    int right = std::min(r.x + r.w, area.x + area.w);
    int top = std::max(r.y, area.y);
    int bottom = std::min(r.y + 32, area.y + area.h);
    return right - left >= std::min(r.w, 64) && bottom > top;
}

}  // namespace

const void* cursor_owner = nullptr;
Cursor shown_cursor = Cursor::Default;

struct Window::Impl {
    SDL_Window* window = nullptr;
    SDL_Rect normal{SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 0, 0};
    bool video = false;
    std::string error;
    SDL_Cursor* cursors[13] = {};
    Cursor cursor = Cursor::Default;
    bool borderless = false;
    FrameTest frame;
    FrameLook look;
};

Window::Window(const char* title, int width, int height, const WindowOptions& o) : Window(title, width, height, o, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED) {}

Window::Window(const char* title, int width, int height, const WindowOptions& o, int x, int y) : impl_(std::make_unique<Impl>()) {
    SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI, "composition");
    SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        impl_->error = SDL_GetError();
        return;
    }
    impl_->video = true;
    impl_->borderless = o.borderless;

    SDL_WindowFlags flags = 0;
    if (o.resizable) flags |= SDL_WINDOW_RESIZABLE;
    if (o.high_dpi) flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (o.fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
    if (o.borderless) flags |= SDL_WINDOW_BORDERLESS;
    if (o.maximized) flags |= SDL_WINDOW_MAXIMIZED;
    if (o.always_on_top) flags |= SDL_WINDOW_ALWAYS_ON_TOP;
    if (o.transparent) flags |= SDL_WINDOW_TRANSPARENT;

    SDL_Window* parent = o.parent ? o.parent->window_.impl_->window : nullptr;
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetStringProperty(props, SDL_PROP_WINDOW_CREATE_TITLE_STRING, title ? title : "");
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, width);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, height);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER, x);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_Y_NUMBER, y);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, static_cast<Sint64>(flags));
    if (parent) SDL_SetPointerProperty(props, SDL_PROP_WINDOW_CREATE_PARENT_POINTER, parent);
    if (parent && o.modal) SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_MODAL_BOOLEAN, true);
    postEvent();
    impl_->window = SDL_CreateWindowWithProperties(props);
    SDL_DestroyProperties(props);
    impl_->normal = SDL_Rect{x, y, width, height};
    if (!impl_->window) {
        impl_->error = SDL_GetError();
        return;
    }
    SDL_StartTextInput(impl_->window);
    SDL_SetPointerProperty(SDL_GetWindowProperties(impl_->window), kImplProperty, &impl_->normal);
    if (!o.maximized && !o.fullscreen) rememberNormal(SDL_GetWindowID(impl_->window));
}

Window::~Window() {
    if (cursor_owner == impl_.get()) {
        if (shown_cursor == Cursor::None) SDL_ShowCursor();
        cursor_owner = nullptr;
        shown_cursor = Cursor::Default;
    }
    for (SDL_Cursor* cursor : impl_->cursors)
        if (cursor) SDL_DestroyCursor(cursor);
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

std::string Window::title() const { return impl_->window ? SDL_GetWindowTitle(impl_->window) : ""; }

bool Window::resizable() const { return impl_->window && (SDL_GetWindowFlags(impl_->window) & SDL_WINDOW_RESIZABLE) != 0; }

bool Window::maximized() const { return impl_->window && (SDL_GetWindowFlags(impl_->window) & SDL_WINDOW_MAXIMIZED) != 0; }

void Window::minimize() {
    if (impl_->window) SDL_MinimizeWindow(impl_->window);
}

void Window::toggleMaximize() {
    if (!impl_->window) return;
    if (maximized())
        SDL_RestoreWindow(impl_->window);
    else
        SDL_MaximizeWindow(impl_->window);
}

void Window::setFrame(FrameTest test) {
    if (!impl_->window) return;
    impl_->frame = std::move(test);
    if (!impl_->frame) {
        SDL_SetWindowHitTest(impl_->window, nullptr, nullptr);
        SDL_SetWindowBordered(impl_->window, !impl_->borderless);
        return;
    }
    SDL_SetWindowBordered(impl_->window, false);
    auto test_point = [](SDL_Window* window, const SDL_Point* point, void* data) {
        static constexpr SDL_HitTestResult results[] = {
            SDL_HITTEST_NORMAL,       SDL_HITTEST_DRAGGABLE,          SDL_HITTEST_RESIZE_TOPLEFT, SDL_HITTEST_RESIZE_TOP,        SDL_HITTEST_RESIZE_TOPRIGHT,
            SDL_HITTEST_RESIZE_RIGHT, SDL_HITTEST_RESIZE_BOTTOMRIGHT, SDL_HITTEST_RESIZE_BOTTOM,  SDL_HITTEST_RESIZE_BOTTOMLEFT, SDL_HITTEST_RESIZE_LEFT,
        };
        const Impl& impl = *static_cast<const Impl*>(data);
        if (!impl.frame || (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN)) return SDL_HITTEST_NORMAL;
        return results[static_cast<std::size_t>(impl.frame(static_cast<float>(point->x), static_cast<float>(point->y)))];
    };
    SDL_SetWindowHitTest(impl_->window, test_point, impl_.get());
}

void Window::setFrameLook(const FrameLook& look) {
    if (!impl_->window || look == impl_->look) return;
    impl_->look = look;
#ifdef _WIN32
    HWND window = static_cast<HWND>(SDL_GetPointerProperty(SDL_GetWindowProperties(impl_->window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
    if (!window) return;
    constexpr DWORD corner_attribute = 33;
    DWORD corners = static_cast<DWORD>(look.corners == Corners::Square ? 1 : look.corners == Corners::Round ? 2 : look.corners == Corners::Small ? 3 : 0);
    DwmSetWindowAttribute(window, corner_attribute, &corners, sizeof(corners));
    MARGINS margins{0, 0, 0, look.shadow ? 1 : 0};
    DwmExtendFrameIntoClientArea(window, &margins);
#endif
}

void Window::waitClose() {
    if (!impl_->window) return;
    for (SDL_Event e; SDL_WaitEvent(&e);)
        if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) return;
}

void Window::setCursor(Cursor cursor) {
    if (!impl_->window) return;
    impl_->cursor = cursor;
    SDL_Window* focus = SDL_GetMouseFocus();
    if (!focus || focus == impl_->window) applyCursor();
}

void Window::applyCursor() {
    Cursor cursor = impl_->cursor;
    if (!impl_->window || (cursor_owner == impl_.get() && shown_cursor == cursor)) return;
    if (shown_cursor == Cursor::None && cursor != Cursor::None) SDL_ShowCursor();
    cursor_owner = impl_.get();
    shown_cursor = cursor;
    if (cursor == Cursor::None) {
        SDL_HideCursor();
        return;
    }
    static constexpr SDL_SystemCursor kinds[13] = {
        SDL_SYSTEM_CURSOR_DEFAULT,   SDL_SYSTEM_CURSOR_DEFAULT,   SDL_SYSTEM_CURSOR_POINTER, SDL_SYSTEM_CURSOR_TEXT,        SDL_SYSTEM_CURSOR_MOVE,
        SDL_SYSTEM_CURSOR_CROSSHAIR, SDL_SYSTEM_CURSOR_WAIT,      SDL_SYSTEM_CURSOR_PROGRESS, SDL_SYSTEM_CURSOR_NOT_ALLOWED, SDL_SYSTEM_CURSOR_EW_RESIZE,
        SDL_SYSTEM_CURSOR_NS_RESIZE, SDL_SYSTEM_CURSOR_NWSE_RESIZE, SDL_SYSTEM_CURSOR_NESW_RESIZE,
    };
    std::size_t at = static_cast<std::size_t>(cursor);
    if (!impl_->cursors[at]) impl_->cursors[at] = SDL_CreateSystemCursor(kinds[at]);
    if (impl_->cursors[at]) SDL_SetCursor(impl_->cursors[at]);
}

unsigned Window::id() const { return impl_->window ? SDL_GetWindowID(impl_->window) : 0; }

bool Window::position(int& x, int& y) const { return impl_->window && SDL_GetWindowPosition(impl_->window, &x, &y); }

void Window::raise() {
    if (impl_->window) SDL_RaiseWindow(impl_->window);
}

bool Window::waitAny(Routed& out, int timeout_ms) {
    Uint64 end = SDL_GetTicks() + static_cast<Uint64>(std::max(timeout_ms, 0));
    for (SDL_Event s;;) {
        bool got = false;
        if (timeout_ms < 0) {
            got = SDL_WaitEvent(&s);
        } else {
            Uint64 now = SDL_GetTicks();
            got = timeout_ms == 0 ? SDL_PollEvent(&s) : SDL_WaitEventTimeout(&s, now < end ? static_cast<Sint32>(end - now) : 0);
        }
        if (!got) return false;
        out.quit = s.type == SDL_EVENT_QUIT;
        out.window = s.type == dialogEvent() && s.user.data1 ? static_cast<DialogRequest*>(s.user.data1)->window : windowOf(s);
        if (convert(s, out.event)) return true;
        if (timeout_ms > 0 && SDL_GetTicks() >= end) return false;
    }
}

void Window::watchLive(std::function<void(unsigned window)> update) {
    static std::function<void(unsigned)> current;
    auto watch = [](void*, SDL_Event* e) {
        if (e->type == SDL_EVENT_WINDOW_EXPOSED && e->window.data1 == 1 && current && SDL_IsMainThread()) current(e->window.windowID);
        return true;
    };
    if (current) SDL_RemoveEventWatch(watch, nullptr);
    current = std::move(update);
    if (current) SDL_AddEventWatch(watch, nullptr);
}

std::string Window::state() const {
    if (!impl_->window) return {};
    rememberNormal(SDL_GetWindowID(impl_->window));
    SDL_Rect r = impl_->normal;
    if (r.x == SDL_WINDOWPOS_UNDEFINED || r.y == SDL_WINDOWPOS_UNDEFINED || r.x == SDL_WINDOWPOS_CENTERED || r.y == SDL_WINDOWPOS_CENTERED) {
        SDL_Rect area{};
        SDL_DisplayID display = SDL_GetDisplayForWindow(impl_->window);
        if (!display || !SDL_GetDisplayUsableBounds(display, &area)) area = SDL_Rect{0, 0, r.w, r.h};
        r.x = area.x + (area.w - r.w) / 2;
        r.y = area.y + (area.h - r.h) / 2;
    }
    bool maximized = (SDL_GetWindowFlags(impl_->window) & SDL_WINDOW_MAXIMIZED) != 0;
    return std::to_string(r.x) + " " + std::to_string(r.y) + " " + std::to_string(r.w) + " " + std::to_string(r.h) + " " + (maximized ? "1" : "0");
}

bool Window::restoreState(const std::string& text) {
    if (!impl_->window) return false;
    SDL_Rect r{};
    int maximized = 0;
    char extra = 0;
    if (std::sscanf(text.c_str(), "%d %d %d %d %d %c", &r.x, &r.y, &r.w, &r.h, &maximized, &extra) != 5 || r.w <= 0 || r.h <= 0 || (maximized != 0 && maximized != 1)) return false;
    int count = 0;
    SDL_DisplayID* displays = SDL_GetDisplays(&count);
    bool seen = false;
    for (int i = 0; displays && i < count && !seen; ++i) {
        SDL_Rect area{};
        if (!SDL_GetDisplayUsableBounds(displays[i], &area) || !visibleOn(r, area)) continue;
        seen = true;
        r.w = std::min(r.w, area.w);
        r.h = std::min(r.h, area.h);
        r.x = std::max(area.x, std::min(r.x, area.x + area.w - r.w));
        r.y = std::max(area.y, std::min(r.y, area.y + area.h - r.h));
    }
    SDL_free(displays);
    if (!seen) {
        SDL_Rect area{};
        SDL_DisplayID primary = SDL_GetPrimaryDisplay();
        if (primary && SDL_GetDisplayUsableBounds(primary, &area) && area.w > 0 && area.h > 0) {
            r.w = std::min(r.w, area.w);
            r.h = std::min(r.h, area.h);
            r.x = area.x + (area.w - r.w) / 2;
            r.y = area.y + (area.h - r.h) / 2;
        }
    }
    if (SDL_GetWindowFlags(impl_->window) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED)) SDL_RestoreWindow(impl_->window);
    SDL_SetWindowSize(impl_->window, r.w, r.h);
    SDL_SetWindowPosition(impl_->window, r.x, r.y);
    SDL_SyncWindow(impl_->window);
    impl_->normal = r;
    if (maximized) SDL_MaximizeWindow(impl_->window);
    return true;
}

bool Window::darkTheme() {
    int& theme = themeCache();
    if (theme < 0) theme = SDL_GetSystemTheme() == SDL_SYSTEM_THEME_DARK ? 1 : 0;
    return theme == 1;
}

void Window::forceTheme(int theme) { themeCache() = theme; }

void Window::wake(unsigned window) {
    SDL_Event e{};
    e.type = postEvent();
    e.user.code = kPostCode;
    e.user.windowID = window;
    SDL_PushEvent(&e);
}

bool Window::waitEvent(Event& e) {
    if (!impl_->window) return false;
    for (SDL_Event s; SDL_WaitEvent(&s);)
        if (convert(s, e)) return true;
    return false;
}

bool Window::waitEvent(Event& e, int timeout_ms) {
    if (!impl_->window) return false;
    Uint64 end = SDL_GetTicks() + static_cast<Uint64>(std::max(timeout_ms, 0));
    for (SDL_Event s;;) {
        Uint64 now = SDL_GetTicks();
        if (!SDL_WaitEventTimeout(&s, now < end ? static_cast<Sint32>(end - now) : 0)) return false;
        if (convert(s, e)) return true;
    }
}

bool Window::pollEvent(Event& e) {
    if (!impl_->window) return false;
    SDL_PumpEvents();
    for (SDL_Event s; SDL_PeepEvents(&s, 1, SDL_GETEVENT, SDL_EVENT_FIRST, SDL_EVENT_LAST) == 1;)
        if (convert(s, e)) return true;
    return false;
}

std::string Window::clipboard() const {
    if (!impl_->window) return {};
    char* text = SDL_GetClipboardText();
    std::string out = text ? text : "";
    SDL_free(text);
    return out;
}

void Window::showFileDialog(FileDialog kind, const std::vector<FileFilter>& filters, const std::string& location, std::function<void(std::vector<std::string>)> done) {
    auto* request = new DialogRequest;
    request->done = std::move(done);
    request->location = location;
    request->window = id();
    for (const FileFilter& f : filters) {
        request->names.push_back(f.name.empty() ? f.pattern : f.name);
        request->patterns.push_back(cleanPattern(f.pattern));
    }
    for (std::size_t i = 0; i < request->names.size(); ++i) request->filters.push_back(SDL_DialogFileFilter{request->names[i].c_str(), request->patterns[i].c_str()});
    dialogEvent();
    SDL_Window* parent = impl_ ? impl_->window : nullptr;
    const SDL_DialogFileFilter* list = request->filters.empty() ? nullptr : request->filters.data();
    int count = static_cast<int>(request->filters.size());
    const char* where = request->location.empty() ? nullptr : request->location.c_str();
    switch (kind) {
        case FileDialog::Open: SDL_ShowOpenFileDialog(dialogDone, request, parent, list, count, where, false); break;
        case FileDialog::OpenMany: SDL_ShowOpenFileDialog(dialogDone, request, parent, list, count, where, true); break;
        case FileDialog::Save: SDL_ShowSaveFileDialog(dialogDone, request, parent, list, count, where); break;
        case FileDialog::Folder: SDL_ShowOpenFolderDialog(dialogDone, request, parent, where, false); break;
    }
}

void Window::setClipboard(const std::string& text) {
    if (impl_->window) SDL_SetClipboardText(text.c_str());
}

void Window::startTextInput() {
    if (impl_->window) SDL_StartTextInput(impl_->window);
}

void Window::stopTextInput() {
    if (impl_->window) SDL_StopTextInput(impl_->window);
}

void Window::clearComposition() {
    if (impl_->window) SDL_ClearComposition(impl_->window);
}

void Window::setTextArea(float x, float y, float width, float height) {
    if (!impl_->window) return;
    SDL_Rect area{static_cast<int>(x), static_cast<int>(y), static_cast<int>(width), static_cast<int>(height)};
    SDL_SetTextInputArea(impl_->window, &area, 0);
}

}  // namespace cx::gui
