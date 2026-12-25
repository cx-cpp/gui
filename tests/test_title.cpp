#include <SDL3/SDL.h>

#include <cmath>
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <string>

static int failed = 0;
#define CHECK(c)                                               \
    do {                                                       \
        if (!(c)) {                                            \
            std::printf("FAILED line %d: %s\n", __LINE__, #c); \
            ++failed;                                          \
        }                                                      \
    } while (0)

namespace cx::gui {
struct FrameProbe {
    using Part = Window::FramePart;
    static Part at(Ui& ui, float x, float y) { return ui.framePart(x, y); }
    using Corners = Window::Corners;
    static bool looks(Ui& ui, Corners corners, bool shadow) { return ui.frameLook() == Window::FrameLook{corners, shadow}; }
};
}  // namespace cx::gui

using namespace cx::gui;
using namespace cx::gui::detail;
using Part = FrameProbe::Part;

static bool near(float a, float b) { return std::fabs(a - b) < 0.01f; }

static void mouse(Ui& ui, EventType type, float x, float y) {
    Event e;
    e.type = type;
    e.x = x;
    e.y = y;
    e.button = MouseButton::Left;
    ui.handle(e);
}

static void click(Ui& ui, float x, float y) {
    mouse(ui, EventType::MouseDown, x, y);
    mouse(ui, EventType::MouseUp, x, y);
}

static bool realWindows() {
    const char* driver = SDL_GetCurrentVideoDriver();
    return driver && std::string(driver) != "dummy";
}

static void settle() {
    for (int i = 0; i < 20; ++i) {
        SDL_PumpEvents();
        SDL_Delay(realWindows() ? 20 : 0);
    }
}

static bool bordered() {
    int count = 0;
    SDL_Window** list = SDL_GetWindows(&count);
    bool yes = count > 0 && !(SDL_GetWindowFlags(list[0]) & SDL_WINDOW_BORDERLESS);
    SDL_free(list);
    return yes;
}

static const RectCommand* box(const Ui& ui, float x, float y, float width, float height) {
    for (const RectCommand& r : ui.drawList().rects())
        if (near(r.x, x) && near(r.y, y) && near(r.width, width) && near(r.height, height)) return &r;
    return nullptr;
}

static void testDefault() {
    Window window("Plain", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.add(button("a", nullptr));
    ui.paint();
    CHECK(bordered());
    CHECK(FrameProbe::at(ui, 1, 1) == Part::Content);
    CHECK(window.title() == "Plain");

    ui.setTitleBar(titleBar());
    ui.paint();
    CHECK(!realWindows() || !bordered());
    CHECK(box(ui, 0, 0, 400, 35));
    CHECK(FrameProbe::at(ui, 100, 17) == Part::Title);
    CHECK(FrameProbe::at(ui, 380, 17) == Part::Content);
    CHECK(FrameProbe::at(ui, 100, 60) == Part::Content);

    ui.setTitleBar(nullptr);
    ui.paint();
    CHECK(bordered());
    CHECK(!box(ui, 0, 0, 400, 34));
}

static void testEdges() {
    Window window("Edges", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setTitleBar(titleBar());
    CHECK(FrameProbe::at(ui, 1, 1) == Part::TopLeft);
    CHECK(FrameProbe::at(ui, 200, 1) == Part::Top);
    CHECK(FrameProbe::at(ui, 399, 1) == Part::TopRight);
    CHECK(FrameProbe::at(ui, 399, 150) == Part::Right);
    CHECK(FrameProbe::at(ui, 399, 299) == Part::BottomRight);
    CHECK(FrameProbe::at(ui, 200, 299) == Part::Bottom);
    CHECK(FrameProbe::at(ui, 1, 299) == Part::BottomLeft);
    CHECK(FrameProbe::at(ui, 1, 150) == Part::Left);

    Window fixed("Fixed", 400, 300, {.resizable = false});
    Renderer other(fixed);
    Ui still(fixed, other);
    still.setTitleBar(titleBar());
    CHECK(FrameProbe::at(still, 1, 150) == Part::Content);
    CHECK(FrameProbe::at(still, 200, 1) == Part::Title);
    CHECK(FrameProbe::at(still, 400 - 46 - 10, 17) == Part::Content);
    CHECK(FrameProbe::at(still, 400 - 92 - 10, 17) == Part::Title);
}

static void testButtons() {
    Window window("Buttons", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    int clicks = 0;
    std::string search;
    ui.setTitleBar(titleBar(button("mine", [&] { ++clicks; }), input("Search", search)));
    ui.add(button("page", nullptr));
    CHECK(ui.setStyle("titlebar { padding: 0; gap: 10px; background: #102030; height: 50px; } titlebar > button { width: 60px; height: 20px; } titlebar input { width: 80px; height: 20px; }"
                      "titlebutton { width: 40px; } titlebutton:hover { background: #00ff00; } titlebutton.close:hover { background: #ff0000; }"));
    ui.paint();
    const RectCommand* bar = box(ui, 0, 0, 400, 50);
    CHECK(bar && bar->color == (Color{0x10, 0x20, 0x30, 255}));
    CHECK(FrameProbe::at(ui, 30, 25) == Part::Content);
    CHECK(FrameProbe::at(ui, 30, 45) == Part::Title);
    CHECK(FrameProbe::at(ui, 100, 25) == Part::Content);
    CHECK(FrameProbe::at(ui, 250, 25) == Part::Title);
    CHECK(FrameProbe::at(ui, 290, 25) == Part::Content);
    click(ui, 30, 25);
    CHECK(clicks == 1);

    click(ui, 100, 25);
    Event e;
    e.type = EventType::Text;
    e.text = "abc";
    ui.handle(e);
    CHECK(search == "abc");
    ui.paint();
    CHECK(!ui.needsRedraw());

    mouse(ui, EventType::MouseMove, 300, 25);
    CHECK(ui.needsRedraw());
    ui.paint();
    const RectCommand* hover = box(ui, 280, 0, 40, 49);
    CHECK(hover && hover->color == (Color{0, 255, 0, 255}));
    mouse(ui, EventType::MouseMove, 380, 25);
    ui.paint();
    hover = box(ui, 360, 0, 40, 49);
    CHECK(hover && hover->color == (Color{255, 0, 0, 255}));

    CHECK(!window.maximized());
    click(ui, 340, 25);
    settle();
    ui.paint();
    if (realWindows()) {
        CHECK(window.maximized());
        CHECK(FrameProbe::at(ui, 1, 150) == Part::Content);
        window.toggleMaximize();
        settle();
    }
    CHECK(!window.maximized());
    ui.paint();

    CHECK(!ui.closed());
    Size size = window.size();
    click(ui, static_cast<float>(size.width) - 20, 25);
    CHECK(ui.closed());
}

static void testCloseIcon() {
    Window window("Icon", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setTitleBar(titleBar());
    ui.paint();
    Color middle = renderer.pixel(380, 17);
    Color side = renderer.pixel(380, 13);
    CHECK(middle.r < 100);
    CHECK(side.r > 200);
}

static void testGradientCorners() {
    Window window("Corners", 700, 300);
    Renderer renderer(window);
    for (int width = 560; width <= 640; width += 8)
        for (int degrees : {90, 110, 135, 160, 200}) {
            double angle = degrees * 3.14159265358979 / 180;
            auto gradient = std::make_shared<Gradient>();
            gradient->x = static_cast<float>(std::sin(angle));
            gradient->y = static_cast<float>(-std::cos(angle));
            gradient->stops = {{Color{200, 85, 96, 255}}, {Color{201, 103, 75, 255}}};
            DrawList list;
            list.gradient(20, 20, static_cast<float>(width), 220, gradient, BoxShape{{18, 18, 18, 18}, {0, 0, 0, 0}});
            renderer.fill(0, 0, 0, 255);
            renderer.draw(list);
            for (int x : {29, 20 + width - 9})
                for (int y : {29, 231}) CHECK(renderer.pixel(x, y).r > 100);
        }
}

static void testFrameLook() {
    using Corners = FrameProbe::Corners;
    Window window("Look", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    auto check = [&](const char* css, Corners corners, bool shadow) {
        CHECK(ui.setStyle(css));
        ui.paint();
        CHECK(FrameProbe::looks(ui, corners, shadow));
    };
    check("", Corners::System, false);
    check("window { border-radius: 0; }", Corners::Square, false);
    ui.setTitleBar(titleBar());
    check("", Corners::Round, true);
    check("window { border-radius: 0; }", Corners::Square, true);
    check("window { border-radius: 4px; }", Corners::Small, true);
    check("window { border-radius: 12px; }", Corners::Round, true);
    check("window { box-shadow: none; }", Corners::Round, false);
    check("window { box-shadow: none; box-shadow: 0 4px 12px black; }", Corners::Round, true);
    check("window { --r: 0; border-radius: var(--r); box-shadow: none; }", Corners::Square, false);
    ui.setTitleBar(nullptr);
    check("", Corners::System, false);
}

static void testMenu() {
    Window window("Menu", 400, 300);
    Renderer renderer(window);
    Ui ui(window, renderer);
    int runs = 0;
    ui.setMenuBar(menuBar(menu("File", item("Run", [&] { ++runs; }))));
    ui.setTitleBar(titleBar(label("Title")));
    ui.add(button("page", nullptr));
    ui.paint();
    click(ui, 20, 34 + 14);
    ui.paint();
    CHECK(FrameProbe::at(ui, 200, 17) == Part::Content);
    click(ui, 200, 17);
    CHECK(FrameProbe::at(ui, 200, 17) == Part::Title);
    click(ui, 20, 34 + 14);
    ui.paint();
    click(ui, 30, 34 + 28 + 18);
    CHECK(runs == 1);

    std::string text = "one";
    ui.setTitleBar(label("Text: ", text));
    ui.paint();
    CHECK(!ui.needsRedraw());
    text = "two";
    CHECK(ui.needsRedraw());
    CHECK(ui.setStyle("titlebar { display: none; }"));
    ui.paint();
    CHECK(!box(ui, 0, 0, 400, 34));
}

int main() {
    testDefault();
    testEdges();
    testButtons();
    testMenu();
    testFrameLook();
    testCloseIcon();
    testGradientCorners();
    std::printf(failed ? "%d checks failed\n" : "ok\n", failed);
    return failed != 0;
}
