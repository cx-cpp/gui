#include <SDL3/SDL.h>

#include <cstdio>
#include <cx/gui/ui.hpp>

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

static Event mouse(EventType type, float x, float y, MouseButton b = MouseButton::Left) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.button = b;
    return e;
}

static void click(Ui& ui, float x, float y) {
    ui.handle(mouse(EventType::MouseDown, x, y));
    ui.handle(mouse(EventType::MouseUp, x, y));
}

static bool rectIs(const RectCommand& r, float x, float y, float w, float h) {
    return r.x == x && r.y == y && r.width == w && r.height == h;
}

static bool colorIs(Color c, int r, int g, int b) { return c.r == r && c.g == g && c.b == b && c.a == 255; }

struct Fixture {
    Window window{"test", 300, 200};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int clicks = 0;
    bool flag = false;

    Fixture() {
        ui.add(column(button("A", [this] { ++clicks; }), checkbox("B", flag)));
        ui.paint();
    }
};

static void testLayout() {
    Fixture f;
    const auto& r = f.ui.drawList().rects();
    CHECK(r.size() == 4);
    CHECK(rectIs(r[0], 8, 8, 160, 28));
    CHECK(rectIs(r[2], 12, 50, 16, 16));
    f.flag = true;
    f.ui.paint();
    const auto& r2 = f.ui.drawList().rects();
    CHECK(r2.size() == 5);
    CHECK(rectIs(r2[4], 15, 54, 10, 8) && r2[4].image);
}

static void testAddMultiple() {
    Window window("test", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.add(button("A", nullptr));
    ui.add(button("B", nullptr));
    ui.paint();
    const auto& r = ui.drawList().rects();
    CHECK(r.size() == 4);
    CHECK(rectIs(r[0], 8, 8, 160, 28));
    CHECK(rectIs(r[2], 8, 44, 160, 28));
}

static void testButtonClick() {
    Fixture f;
    click(f.ui, 20, 20);
    CHECK(f.clicks == 1);
    click(f.ui, 20, 20);
    CHECK(f.clicks == 2);

    click(f.ui, 250, 150);
    CHECK(f.clicks == 2);

    f.ui.handle(mouse(EventType::MouseDown, 20, 20));
    f.ui.handle(mouse(EventType::MouseUp, 250, 150));
    CHECK(f.clicks == 2);

    f.ui.handle(mouse(EventType::MouseDown, 250, 150));
    f.ui.handle(mouse(EventType::MouseUp, 20, 20));
    CHECK(f.clicks == 2);

    f.ui.handle(mouse(EventType::MouseDown, 20, 20, MouseButton::Right));
    f.ui.handle(mouse(EventType::MouseUp, 20, 20, MouseButton::Right));
    CHECK(f.clicks == 2);

    f.ui.handle(mouse(EventType::MouseUp, 20, 20));
    CHECK(f.clicks == 2);
}

static void testCheckboxToggle() {
    Fixture f;
    CHECK(!f.flag);
    click(f.ui, 20, 50);
    CHECK(f.flag);
    click(f.ui, 100, 50);
    CHECK(!f.flag);
    click(f.ui, 20, 20);
    CHECK(!f.flag);
}

static void testRedrawOnlyWhenNeeded() {
    Fixture f;
    CHECK(!f.ui.needsRedraw());
    f.flag = true;
    CHECK(f.ui.needsRedraw());
    f.ui.paint();
    CHECK(!f.ui.needsRedraw());

    f.ui.handle(mouse(EventType::MouseDown, 20, 20));
    CHECK(f.ui.needsRedraw());
    f.ui.paint();
    CHECK(!f.ui.needsRedraw());

    f.ui.handle(mouse(EventType::MouseMove, 30, 30));
    CHECK(!f.ui.needsRedraw());

    Event expose;
    expose.type = EventType::Expose;
    f.ui.handle(expose);
    CHECK(f.ui.needsRedraw());
}

static void testClickChangesOwnVariable() {
    Fixture f;
    click(f.ui, 20, 50);
    CHECK(f.flag);
    CHECK(f.ui.needsRedraw());
    f.ui.paint();
    CHECK(!f.ui.needsRedraw());
}

static void testPixels() {
    Fixture f;
    CHECK(colorIs(f.renderer.pixel(5, 5), 255, 255, 255));
    CHECK(colorIs(f.renderer.pixel(20, 20), 246, 247, 249));
    CHECK(colorIs(f.renderer.pixel(12, 58), 154, 161, 172));

    f.ui.handle(mouse(EventType::MouseDown, 20, 20));
    f.ui.paint();
    CHECK(colorIs(f.renderer.pixel(20, 20), 225, 228, 233));
    f.ui.handle(mouse(EventType::MouseUp, 20, 20));
    f.ui.paint();
    CHECK(colorIs(f.renderer.pixel(20, 20), 236, 238, 242));
    Event leave;
    leave.type = EventType::MouseLeave;
    f.ui.handle(leave);
    f.ui.paint();
    CHECK(colorIs(f.renderer.pixel(20, 20), 246, 247, 249));

    click(f.ui, 20, 50);
    f.ui.paint();
    CHECK(colorIs(f.renderer.pixel(14, 58), 59, 108, 246));
}

static void testHover() {
    Fixture f;
    CHECK(colorIs(f.renderer.pixel(20, 20), 246, 247, 249));

    f.ui.handle(mouse(EventType::MouseMove, 250, 150));
    CHECK(!f.ui.needsRedraw());

    f.ui.handle(mouse(EventType::MouseMove, 20, 20));
    CHECK(f.ui.needsRedraw());
    f.ui.paint();
    CHECK(colorIs(f.renderer.pixel(20, 20), 236, 238, 242));
    CHECK(colorIs(f.renderer.pixel(12, 58), 154, 161, 172));

    f.ui.handle(mouse(EventType::MouseMove, 60, 25));
    CHECK(!f.ui.needsRedraw());

    f.ui.handle(mouse(EventType::MouseMove, 20, 50));
    CHECK(f.ui.needsRedraw());
    f.ui.paint();
    CHECK(colorIs(f.renderer.pixel(20, 20), 246, 247, 249));
    CHECK(colorIs(f.renderer.pixel(12, 58), 107, 114, 128));

    f.ui.handle(mouse(EventType::MouseMove, 172, 20));
    CHECK(f.ui.needsRedraw());
    f.ui.paint();
    CHECK(colorIs(f.renderer.pixel(20, 20), 246, 247, 249));
    CHECK(colorIs(f.renderer.pixel(12, 58), 154, 161, 172));

    f.ui.handle(mouse(EventType::MouseMove, 20, 20));
    f.ui.paint();
    Event leave;
    leave.type = EventType::MouseLeave;
    f.ui.handle(leave);
    CHECK(f.ui.needsRedraw());
    f.ui.paint();
    CHECK(colorIs(f.renderer.pixel(20, 20), 246, 247, 249));
    f.ui.handle(leave);
    CHECK(!f.ui.needsRedraw());

    f.ui.handle(mouse(EventType::MouseDown, 20, 20));
    f.ui.paint();
    CHECK(colorIs(f.renderer.pixel(20, 20), 225, 228, 233));
    f.ui.handle(mouse(EventType::MouseMove, 250, 150));
    f.ui.handle(mouse(EventType::MouseUp, 250, 150));
    f.ui.paint();
    CHECK(f.clicks == 0);
    CHECK(colorIs(f.renderer.pixel(20, 20), 246, 247, 249));
}

static void testClose() {
    Fixture f;
    CHECK(!f.ui.closed());
    Event e;
    e.type = EventType::Close;
    f.ui.handle(e);
    CHECK(f.ui.closed());
}

static void push(SDL_Event s) { CHECK(SDL_PushEvent(&s)); }

static void testRun() {
    Fixture f;
    SDL_Event down{};
    down.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    down.button.button = SDL_BUTTON_LEFT;
    down.button.x = 20;
    down.button.y = 20;
    push(down);
    SDL_Event up = down;
    up.type = SDL_EVENT_MOUSE_BUTTON_UP;
    push(up);
    down.button.y = 50;
    push(down);
    up.button.y = 50;
    push(up);
    SDL_Event quit{};
    quit.type = SDL_EVENT_QUIT;
    push(quit);
    f.ui.run();
    CHECK(f.clicks == 1);
    CHECK(f.flag);
    CHECK(f.ui.closed());
}

static void testBadWindow() {
    SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "no_such_driver", SDL_HINT_OVERRIDE);
    {
        Window window("bad", 100, 100);
        Renderer renderer(window);
        Ui ui(window, renderer);
        bool flag = false;
        ui.add(column(button("A", nullptr), checkbox("B", flag)));
        ui.paint();
        ui.run();
        CHECK(!ui.closed());
    }
    SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
}

static void testToText() {
    CHECK(detail::toText(42) == "42" && detail::toText(-7L) == "-7");
    CHECK(detail::toText(true) == "true" && detail::toText(false) == "false");
    CHECK(detail::toText(0.1f) == "0.1" && detail::toText(2.0) == "2" && detail::toText(1234567.5) == "1234567.5");
    CHECK(detail::toText(100.0) == "100" && detail::toText(-0.0) == "0" && detail::toText(-1.25) == "-1.25");
    CHECK(detail::toText('x') == "x");
}

static void testLabelRedraw() {
    Window window("test", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    int clicks = 0;
    std::string status = "Ready";
    const char* fixed = "fixed";
    ui.add(column(button("A", [&] { ++clicks; }), label("Clicked ", clicks, " times"), label(status), label(fixed, std::string("temp"), 3)));
    ui.paint();
    CHECK(!ui.needsRedraw());
    clicks = 5;
    CHECK(ui.needsRedraw());
    ui.paint();
    CHECK(!ui.needsRedraw());
    status = "Done";
    CHECK(ui.needsRedraw());
    ui.paint();
    status = "Done";
    CHECK(!ui.needsRedraw());
}

static void testButtonText() {
    Window window("test", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    bool playing = false;
    int likes = 0;
    std::string icon = "A";
    ui.add(column(button(icon, nullptr), button("Like ", likes, [&] { ++likes; }), button(pick(playing, "Stop", "Play"), [&] { playing = !playing; }), label(pick(playing, icon, "-"))));
    ui.paint();
    CHECK(!ui.needsRedraw());
    icon = "B";
    CHECK(ui.needsRedraw());
    ui.paint();
    CHECK(!ui.needsRedraw());
    click(ui, 20, 56);
    CHECK(likes == 1);
    CHECK(ui.needsRedraw());
    ui.paint();
    click(ui, 20, 92);
    CHECK(playing);
    CHECK(ui.needsRedraw());
    ui.paint();
    CHECK(!ui.needsRedraw());
    playing = true;
    CHECK(!ui.needsRedraw());
    LabelPart part = pick(playing, icon, "-");
    CHECK(part() == "B");
    playing = false;
    CHECK(part() == "-");
}

static void testCloseCall() {
    Window window("test", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    int after = 0;
    ui.setMenuBar(menuBar(menu("File", item("Quit", "Ctrl+Q", [&] { ui.close(); }), item("New", "Ctrl+N", [&] { ++after; }))));
    for (SDL_Keycode code : {SDLK_Q, SDLK_N}) {
        SDL_Event s{};
        s.type = SDL_EVENT_KEY_DOWN;
        s.key.key = code;
        s.key.mod = SDL_KMOD_LCTRL;
        CHECK(SDL_PushEvent(&s));
    }
    ui.run();
    CHECK(ui.closed());
    CHECK(after == 0);
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
}

int main() {
    testLayout();
    testAddMultiple();
    testButtonClick();
    testCheckboxToggle();
    testRedrawOnlyWhenNeeded();
    testClickChangesOwnVariable();
    testPixels();
    testHover();
    testClose();
    testRun();
    testToText();
    testLabelRedraw();
    testButtonText();
    testCloseCall();
    testBadWindow();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
