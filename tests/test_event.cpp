#include <SDL3/SDL.h>

#include <cstdio>
#include <cx/gui/window.hpp>

static int failed = 0;
#define CHECK(c)                                               \
    do {                                                       \
        if (!(c)) {                                            \
            std::printf("FAILED line %d: %s\n", __LINE__, #c); \
            ++failed;                                          \
        }                                                      \
    } while (0)

using namespace cx::gui;
using namespace cx::gui::detail;

static void drain(Window& window) {
    Event e;
    while (window.pollEvent(e)) {
    }
}

static void push(const SDL_Event& s) {
    SDL_Event copy = s;
    CHECK(SDL_PushEvent(&copy));
}

static void testEmpty() {
    Window window("test", 200, 120);
    drain(window);
    Event e;
    CHECK(!window.pollEvent(e));
}

static void testClose() {
    Window window("test", 200, 120);
    drain(window);
    SDL_Event s{};
    s.type = SDL_EVENT_QUIT;
    push(s);
    Event e;
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::Close);
    s.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    push(s);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::Close);
}

static void testMouse() {
    Window window("test", 200, 120);
    drain(window);
    Event e;

    SDL_Event s{};
    s.type = SDL_EVENT_MOUSE_MOTION;
    s.motion.x = 12.5f;
    s.motion.y = 30.f;
    s.motion.xrel = 3.f;
    s.motion.yrel = -1.f;
    push(s);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::MouseMove);
    CHECK(e.x == 12.5f && e.y == 30.f);
    CHECK(e.dx == 3.f && e.dy == -1.f);

    SDL_Event down{};
    down.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    down.button.button = SDL_BUTTON_LEFT;
    down.button.x = 40.f;
    down.button.y = 50.f;
    push(down);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::MouseDown);
    CHECK(e.button == MouseButton::Left);
    CHECK(e.x == 40.f && e.y == 50.f);

    down.button.button = SDL_BUTTON_RIGHT;
    push(down);
    CHECK(window.pollEvent(e));
    CHECK(e.button == MouseButton::Right);

    down.button.button = SDL_BUTTON_MIDDLE;
    push(down);
    CHECK(window.pollEvent(e));
    CHECK(e.button == MouseButton::Middle);

    SDL_Event up = down;
    up.type = SDL_EVENT_MOUSE_BUTTON_UP;
    up.button.button = SDL_BUTTON_LEFT;
    push(up);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::MouseUp);
    CHECK(e.button == MouseButton::Left);

    SDL_Event wheel{};
    wheel.type = SDL_EVENT_MOUSE_WHEEL;
    wheel.wheel.x = 0.f;
    wheel.wheel.y = 2.f;
    wheel.wheel.mouse_x = 7.f;
    wheel.wheel.mouse_y = 9.f;
    push(wheel);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::MouseWheel);
    CHECK(e.dx == 0.f && e.dy == 2.f);
    CHECK(e.x == 7.f && e.y == 9.f);
}

static void testKeys() {
    Window window("test", 200, 120);
    drain(window);
    Event e;

    SDL_Event s{};
    s.type = SDL_EVENT_KEY_DOWN;
    s.key.key = SDLK_A;
    s.key.mod = SDL_KMOD_LSHIFT;
    push(s);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::KeyDown);
    CHECK(e.key == Key::A);
    CHECK(e.shift && !e.ctrl && !e.alt);

    s.key.mod = SDL_KMOD_LCTRL | SDL_KMOD_LALT;
    s.key.key = SDLK_V;
    push(s);
    CHECK(window.pollEvent(e));
    CHECK(e.key == Key::V);
    CHECK(!e.shift && e.ctrl && e.alt);

    SDL_Event move{};
    move.type = SDL_EVENT_MOUSE_MOTION;
    SDL_SetModState(SDL_KMOD_LSHIFT);
    push(move);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::MouseMove && e.shift);
    SDL_SetModState(SDL_KMOD_NONE);

    s.type = SDL_EVENT_KEY_UP;
    s.key.key = SDLK_ESCAPE;
    s.key.mod = SDL_KMOD_NONE;
    push(s);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::KeyUp);
    CHECK(e.key == Key::Escape);
    CHECK(!e.shift && !e.ctrl && !e.alt);

    const SDL_Keycode all[] = {SDLK_RETURN, SDLK_KP_ENTER, SDLK_TAB, SDLK_BACKSPACE, SDLK_DELETE, SDLK_LEFT, SDLK_RIGHT, SDLK_UP, SDLK_DOWN, SDLK_HOME, SDLK_END};
    const Key expected[] = {Key::Enter, Key::Enter, Key::Tab, Key::Backspace, Key::Delete, Key::Left, Key::Right, Key::Up, Key::Down, Key::Home, Key::End};
    s.type = SDL_EVENT_KEY_DOWN;
    for (int i = 0; i < 11; ++i) {
        s.key.key = all[i];
        push(s);
        CHECK(window.pollEvent(e));
        CHECK(e.key == expected[i]);
    }
}

static void testAllKeys() {
    Window window("test", 200, 120);
    drain(window);
    const std::pair<SDL_Keycode, Key> keys[] = {{SDLK_A, Key::A},   {SDLK_N, Key::N},     {SDLK_Z, Key::Z},         {SDLK_0, Key::Num0},   {SDLK_9, Key::Num9},
                                                {SDLK_F1, Key::F1}, {SDLK_F12, Key::F12}, {SDLK_PAGEUP, Key::PageUp}, {SDLK_SLASH, Key::Slash}};
    for (const auto& [code, key] : keys) {
        SDL_Event s{};
        s.type = SDL_EVENT_KEY_DOWN;
        s.key.key = code;
        s.key.repeat = true;
        push(s);
        Event e;
        CHECK(window.pollEvent(e));
        CHECK(e.key == key && e.repeat);
    }
}

static void testWaitTimeout() {
    Window window("test", 200, 120);
    drain(window);
    Event e;
    Uint64 start = SDL_GetTicks();
    CHECK(!window.waitEvent(e, 50));
    CHECK(SDL_GetTicks() - start >= 45);
    SDL_Event quit{};
    quit.type = SDL_EVENT_QUIT;
    push(quit);
    CHECK(window.waitEvent(e, 1000));
    CHECK(e.type == EventType::Close);
}

static void testUnknownIsSkipped() {
    Window window("test", 200, 120);
    drain(window);
    SDL_Event f1{};
    f1.type = SDL_EVENT_KEY_DOWN;
    f1.key.key = SDLK_CAPSLOCK;
    push(f1);
    SDL_Event other{};
    other.type = SDL_EVENT_USER;
    push(other);
    SDL_Event esc{};
    esc.type = SDL_EVENT_KEY_DOWN;
    esc.key.key = SDLK_ESCAPE;
    push(esc);
    Event e;
    CHECK(window.pollEvent(e));
    CHECK(e.key == Key::Escape);
    CHECK(!window.pollEvent(e));
}

static void testText() {
    Window window("test", 200, 120);
    drain(window);
    SDL_Event s{};
    s.type = SDL_EVENT_TEXT_INPUT;
    s.text.text = "\xea\xb0\x80\xeb\x82\x98";
    push(s);
    Event e;
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::Text);
    CHECK(e.text == "\xea\xb0\x80\xeb\x82\x98");
}

static void testWindowEvents() {
    Window window("test", 200, 120);
    drain(window);
    Event e;
    SDL_Event s{};
    s.type = SDL_EVENT_WINDOW_RESIZED;
    s.window.data1 = 640;
    s.window.data2 = 480;
    push(s);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::Resize);
    CHECK(e.width == 640 && e.height == 480);

    SDL_Event expose{};
    expose.type = SDL_EVENT_WINDOW_EXPOSED;
    push(expose);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::Expose);

    SDL_Event leave{};
    leave.type = SDL_EVENT_WINDOW_MOUSE_LEAVE;
    push(leave);
    CHECK(window.pollEvent(e));
    CHECK(e.type == EventType::MouseLeave);
    CHECK(!window.pollEvent(e));
}

static void testOrder() {
    Window window("test", 200, 120);
    drain(window);
    SDL_Event s{};
    s.type = SDL_EVENT_KEY_DOWN;
    s.key.key = SDLK_Z;
    push(s);
    s.key.key = SDLK_Y;
    push(s);
    s.key.key = SDLK_X;
    push(s);
    Event e;
    CHECK(window.pollEvent(e) && e.key == Key::Z);
    CHECK(window.pollEvent(e) && e.key == Key::Y);
    CHECK(window.pollEvent(e) && e.key == Key::X);
    CHECK(!window.pollEvent(e));
}

static void testWait() {
    Window window("test", 200, 120);
    drain(window);
    SDL_Event other{};
    other.type = SDL_EVENT_USER;
    push(other);
    SDL_Event s{};
    s.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    s.button.button = SDL_BUTTON_LEFT;
    s.button.x = 3.f;
    s.button.y = 4.f;
    push(s);
    Event e;
    CHECK(window.waitEvent(e));
    CHECK(e.type == EventType::MouseDown);
    CHECK(e.x == 3.f && e.y == 4.f);
}

static void testBadWindow() {
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "no_such_driver", SDL_HINT_OVERRIDE);
    {
        Window window("bad", 100, 100);
        CHECK(!window.ok());
        Event e;
        CHECK(!window.pollEvent(e));
        CHECK(!window.waitEvent(e));
    }
    SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
}

int main() {
    testEmpty();
    testClose();
    testMouse();
    testKeys();
    testAllKeys();
    testWaitTimeout();
    testUnknownIsSkipped();
    testText();
    testWindowEvents();
    testOrder();
    testWait();
    testBadWindow();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
