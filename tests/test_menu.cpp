#include <SDL3/SDL.h>

#include <cmath>
#include <cstdio>
#include <cx/gui/ui.hpp>
#include <fstream>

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

static void move(Ui& ui, float x, float y) { ui.handle(mouse(EventType::MouseMove, x, y)); }

static void click(Ui& ui, float x, float y) {
    ui.handle(mouse(EventType::MouseDown, x, y));
    ui.handle(mouse(EventType::MouseUp, x, y));
}

static void key(Ui& ui, Key k) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    ui.handle(e);
}

static bool colorIs(Color c, int r, int g, int b) { return c.r == r && c.g == g && c.b == b; }

static bool near(float a, float b) { return std::fabs(a - b) < 0.01f; }

static bool matches(const RectCommand& r, float x, float y, float w, float h) {
    const float* b = r.shape.border;
    bool outer = near(r.x, x) && near(r.y, y) && near(r.width, w) && near(r.height, h);
    bool inner = near(r.x + b[3], x) && near(r.y + b[0], y) && near(r.width - b[1] - b[3], w) && near(r.height - b[0] - b[2], h);
    return outer || inner;
}

static int indexOf(const std::vector<RectCommand>& rects, float x, float y, float w, float h) {
    for (std::size_t i = 0; i < rects.size(); ++i)
        if (matches(rects[i], x, y, w, h)) return static_cast<int>(i);
    return -1;
}

static bool has(const std::vector<RectCommand>& rects, float x, float y, float w, float h) {
    return indexOf(rects, x, y, w, h) >= 0;
}

static const Color kIdleButton{60, 64, 72, 255};

static const char* const kClassic =
    "* { all: unset; } menu::popup, combo::popup { all: unset; background: #22252c; border: 1px solid #464b55; padding: 4px 0; } menu::popup { margin: -1px; } item:hover { background: #4b505a; }"
    "scrollbar, scrollbar::thumb { all: unset; } scrollbar { width: 10px; } scrollbar::thumb { min-height: 20px; background: #3c4048; }";

struct Fixture {
    Window window{"menu", 300, 200};
    Renderer renderer{window};
    Ui ui{window, renderer};
    int a = 0;
    int b = 0;
    int news = 0;
    int opens = 0;
    int quits = 0;
    int zooms = 0;
    int abouts = 0;

    Fixture() {
        ui.setMenuBar(menuBar(menu("File", item("New", "Ctrl+N", [this] { ++news; }), item("Open", [this] { ++opens; }), separator(),
                                   item("Quit", [this] { ++quits; })),
                              menu("View", item("Zoom", [this] { ++zooms; })), menu("Help", item("About", [this] { ++abouts; }))));
        ui.add(column(row(button("A", [this] { ++a; }), button("B", [this] { ++b; }))));
        ui.setStyle(kClassic);
        ui.paint();
    }

    const std::vector<RectCommand>& rects() { return ui.drawList().rects(); }
    bool filePanel() { return has(rects(), 4, 28, 160, 101); }
    bool viewPanel() { return has(rects(), 84, 28, 160, 36); }
    bool helpPanel() { return has(rects(), 140, 28, 160, 36); }
    void paint() { ui.paint(); }
};

static void testLayout() {
    Fixture f;
    const auto& r = f.rects();
    CHECK(r.size() == 3);
    CHECK(has(r, 8, 36, 160, 28));
    CHECK(has(r, 176, 36, 160, 28));
    CHECK(has(r, 0, 0, 300, 28));
    CHECK(colorIs(f.renderer.pixel(290, 14), 24, 26, 32));
    CHECK(!f.filePanel());
}

static void testOpenClose() {
    Fixture f;
    click(f.ui, 44, 14);
    CHECK(f.ui.needsRedraw());
    f.paint();
    CHECK(f.filePanel());
    CHECK(has(f.rects(), 3, 27, 162, 103));
    CHECK(has(f.rects(), 4, 0, 80, 28));
    CHECK(colorIs(f.renderer.pixel(84, 30), 34, 37, 44));
    CHECK(colorIs(f.renderer.pixel(10, 14), 60, 64, 72));
    CHECK(colorIs(f.renderer.pixel(20, 45), 34, 37, 44));

    click(f.ui, 44, 14);
    f.paint();
    CHECK(!f.filePanel());

    click(f.ui, 44, 14);
    click(f.ui, 124, 14);
    f.paint();
    CHECK(!f.filePanel());
    CHECK(f.viewPanel());

    click(f.ui, 124, 14);
    f.paint();
    CHECK(!f.viewPanel());
}

static void testHoverSwitch() {
    Fixture f;
    move(f.ui, 44, 14);
    f.paint();
    CHECK(!f.filePanel());
    CHECK(colorIs(f.renderer.pixel(10, 14), 75, 80, 90));

    click(f.ui, 44, 14);
    move(f.ui, 124, 14);
    CHECK(f.ui.needsRedraw());
    f.paint();
    CHECK(!f.filePanel());
    CHECK(f.viewPanel());

    move(f.ui, 130, 20);
    CHECK(!f.ui.needsRedraw());

    move(f.ui, 290, 14);
    f.paint();
    CHECK(f.viewPanel());
}

static void testItemClick() {
    Fixture f;
    click(f.ui, 44, 14);
    click(f.ui, 84, 46);
    CHECK(f.news == 1 && f.a == 0);
    f.paint();
    CHECK(!f.filePanel());

    click(f.ui, 44, 14);
    click(f.ui, 84, 74);
    CHECK(f.opens == 1 && f.news == 1);
    f.paint();
    CHECK(!f.filePanel());

    click(f.ui, 44, 14);
    click(f.ui, 84, 111);
    CHECK(f.quits == 1);

    click(f.ui, 44, 14);
    click(f.ui, 84, 92);
    f.paint();
    CHECK(f.filePanel());
    CHECK(f.news == 1 && f.opens == 1 && f.quits == 1);

    click(f.ui, 84, 30);
    f.paint();
    CHECK(f.filePanel());

    click(f.ui, 84, 46);
    CHECK(f.news == 2 && f.a == 0);
}

static void testOutsideClick() {
    Fixture f;
    click(f.ui, 44, 14);
    click(f.ui, 250, 50);
    CHECK(f.b == 0);
    f.paint();
    CHECK(!f.filePanel());
    click(f.ui, 250, 50);
    CHECK(f.b == 1);

    click(f.ui, 44, 14);
    click(f.ui, 250, 150);
    f.paint();
    CHECK(!f.filePanel());

    click(f.ui, 44, 14);
    click(f.ui, 290, 14);
    f.paint();
    CHECK(!f.filePanel());

    click(f.ui, 44, 14);
    f.ui.handle(mouse(EventType::MouseDown, 84, 46));
    f.ui.handle(mouse(EventType::MouseUp, 250, 150));
    CHECK(f.news == 0);
    f.paint();
    CHECK(f.filePanel());
}

static void testEscape() {
    Fixture f;
    key(f.ui, Key::Escape);
    CHECK(!f.ui.needsRedraw());

    click(f.ui, 44, 14);
    f.paint();
    key(f.ui, Key::A);
    CHECK(!f.ui.needsRedraw());
    key(f.ui, Key::Escape);
    CHECK(f.ui.needsRedraw());
    f.paint();
    CHECK(!f.filePanel());
    key(f.ui, Key::Escape);
    CHECK(!f.ui.needsRedraw());
}

static void testBlocking() {
    Fixture f;
    move(f.ui, 250, 50);
    f.paint();
    CHECK(colorIs(f.renderer.pixel(250, 50), 75, 80, 90));

    click(f.ui, 44, 14);
    move(f.ui, 250, 50);
    f.paint();
    CHECK(colorIs(f.renderer.pixel(250, 50), kIdleButton.r, kIdleButton.g, kIdleButton.b));

    move(f.ui, 20, 40);
    f.paint();
    CHECK(colorIs(f.renderer.pixel(20, 40), 75, 80, 90));
    CHECK(colorIs(f.renderer.pixel(20, 100), 34, 37, 44));

    move(f.ui, 30, 30);
    f.paint();
    CHECK(colorIs(f.renderer.pixel(20, 40), 34, 37, 44));
}

static void testRightEdge() {
    Fixture f;
    click(f.ui, 204, 14);
    f.paint();
    CHECK(f.helpPanel());
    CHECK(has(f.rects(), 139, 27, 162, 38));
    click(f.ui, 200, 46);
    CHECK(f.abouts == 1);
}

static void testOrder() {
    Fixture f;
    click(f.ui, 44, 14);
    f.paint();
    int a = indexOf(f.rects(), 8, 36, 160, 28);
    int bar = indexOf(f.rects(), 0, 0, 300, 28);
    int border = indexOf(f.rects(), 3, 27, 162, 103);
    int panel = indexOf(f.rects(), 4, 28, 160, 101);
    CHECK(a >= 0 && bar > a && border > bar && panel > border);
    const auto& items = f.ui.drawList().items();
    CHECK(!items.empty() && !items.back().is_text);
}

static void testFont() {
    const char* path = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    if (!std::ifstream(path).good()) {
        std::printf("note: no font found, font menu check skipped\n");
        return;
    }
    Font font;
    CHECK(font.load(path));
    Fixture f;
    f.ui.setFont(font, 16);
    f.paint();
    float file = font.measure("File", 16) + 24;
    float view = font.measure("View", 16) + 24;
    const auto& texts = f.ui.drawList().texts();
    CHECK(texts.size() == 3 + 2);
    CHECK(has(f.rects(), 0, 0, 300, 28));
    f.ui.handle(mouse(EventType::MouseMove, 10, 14));
    f.paint();
    CHECK(has(f.rects(), 4, 0, file, 28));

    click(f.ui, 10, 14);
    f.paint();
    float width = 24 + font.measure("New", 16) + 32 + font.measure("Ctrl+N", 16);
    CHECK(width > font.measure("File", 16) + 24);
    CHECK(has(f.rects(), 4, 28, width, 101));
    bool found_label = false;
    bool found_shortcut = false;
    for (const TextCommand& t : f.ui.drawList().texts()) {
        if (t.text == "New" && near(t.x, 4 + 12) && near(t.y, 32 + 6)) found_label = true;
        if (t.text == "Ctrl+N" && near(t.x, 4 + width - 12 - font.measure("Ctrl+N", 16)) && near(t.y, 32 + 6)) found_shortcut = true;
    }
    CHECK(found_label);
    CHECK(found_shortcut);
    (void)view;

    f.ui.setFont(font, 32);
    f.paint();
    CHECK(has(f.rects(), 0, 0, 300, 44));
}

static void testReplace() {
    Fixture f;
    move(f.ui, 44, 14);
    click(f.ui, 44, 14);
    int calls = 0;
    f.ui.setMenuBar(menuBar(menu("Only", item("Go", [&] { ++calls; }))));
    f.paint();
    CHECK(f.rects().size() == 3);
    click(f.ui, 44, 14);
    click(f.ui, 44, 46);
    CHECK(calls == 1);

    f.ui.setMenuBar(nullptr);
    f.paint();
    CHECK(has(f.rects(), 8, 8, 160, 28));
    click(f.ui, 20, 20);
    CHECK(f.a == 1);
    key(f.ui, Key::Escape);
    click(f.ui, 44, 14);
}

static void testEmpty() {
    Window window("menu", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setStyle(kClassic);
    ui.setMenuBar(menuBar());
    ui.paint();
    CHECK(has(ui.drawList().rects(), 0, 0, 300, 28));
    click(ui, 10, 10);

    ui.setMenuBar(menuBar(menu("Empty")));
    ui.paint();
    click(ui, 44, 14);
    ui.paint();
    CHECK(has(ui.drawList().rects(), 4, 28, 80, 8));
    click(ui, 44, 14);
    ui.paint();
    CHECK(!has(ui.drawList().rects(), 4, 28, 80, 8));
}

struct SubFixture {
    Window window{"menu", 600, 300};
    Renderer renderer{window};
    Ui ui{window, renderer};
    std::vector<std::string> recent{"a.txt", "b.txt"};
    std::string picked;
    bool wrap = false;
    bool can_save = false;
    int news = 0;
    int saves = 0;
    int deep = 0;
    int plain = 0;

    SubFixture() {
        ui.setMenuBar(menuBar(
            menu("File", item("New", [this] { ++news; }),
                 menu("Recent", items(recent, [this](const std::string& s) {
                          recent.clear();
                          recent.push_back("new.txt");
                          picked = s;
                      }),
                      menu("More", item("Deep", [this] { ++deep; }))),
                 enabled(can_save, item("Save", [this] { ++saves; }))),
            menu("View", check("Wrap", wrap))));
        ui.add(enabled(can_save, column(button("A", [this] { ++plain; }))));
        ui.setStyle(kClassic);
        ui.paint();
    }
    bool panel(float x, float y, float w, float h) {
        ui.paint();
        return has(ui.drawList().rects(), x, y, w, h);
    }
};

static void testSubmenu() {
    SubFixture f;
    click(f.ui, 44, 14);
    CHECK(f.panel(4, 28, 160, 92));
    move(f.ui, 84, 74);
    CHECK(f.panel(164, 56, 160, 92));
    CHECK(f.panel(4, 28, 160, 92));

    click(f.ui, 84, 74);
    CHECK(f.panel(164, 56, 160, 92));

    move(f.ui, 200, 130);
    CHECK(f.panel(324, 112, 160, 36));
    move(f.ui, 340, 130);
    CHECK(f.panel(324, 112, 160, 36));
    move(f.ui, 200, 74);
    CHECK(!f.panel(324, 112, 160, 36));
    CHECK(f.panel(164, 56, 160, 92));

    move(f.ui, 84, 46);
    CHECK(!f.panel(164, 56, 160, 92));

    move(f.ui, 84, 74);
    move(f.ui, 200, 130);
    click(f.ui, 340, 130);
    CHECK(f.deep == 1);
    CHECK(!f.panel(4, 28, 160, 92));

    click(f.ui, 44, 14);
    move(f.ui, 84, 74);
    key(f.ui, Key::Escape);
    CHECK(!f.panel(4, 28, 160, 92));
    click(f.ui, 44, 14);
    CHECK(!f.panel(164, 56, 160, 92));
}

static void testItems() {
    SubFixture f;
    click(f.ui, 44, 14);
    move(f.ui, 84, 74);
    click(f.ui, 200, 102);
    CHECK(f.picked == "b.txt");
    CHECK(!f.panel(4, 28, 160, 92));

    click(f.ui, 44, 14);
    move(f.ui, 84, 74);
    CHECK(f.panel(164, 56, 160, 64));
    f.ui.handle(mouse(EventType::MouseDown, 200, 74));
    move(f.ui, 84, 46);
    move(f.ui, 84, 74);
    f.ui.handle(mouse(EventType::MouseUp, 200, 74));
    f.ui.paint();
    CHECK(f.picked == "b.txt");

    key(f.ui, Key::Escape);
    f.recent.clear();
    click(f.ui, 44, 14);
    move(f.ui, 84, 74);
    CHECK(f.panel(164, 56, 160, 36));
}

static void testCheck() {
    SubFixture f;
    click(f.ui, 124, 14);
    CHECK(!f.panel(96, 42, 10, 8));
    click(f.ui, 120, 46);
    CHECK(f.wrap);
    CHECK(!f.panel(84, 28, 160, 36));
    f.wrap = false;
    CHECK(!f.ui.needsRedraw());
    click(f.ui, 124, 14);
    CHECK(!f.panel(96, 42, 10, 8));
    f.wrap = true;
    CHECK(f.ui.needsRedraw());
    CHECK(f.panel(96, 42, 10, 8));
    CHECK(!f.ui.needsRedraw());
}

static void testEnabled() {
    SubFixture f;
    CHECK(!f.ui.needsRedraw());
    click(f.ui, 20, 50);
    CHECK(f.plain == 0);
    move(f.ui, 20, 50);
    f.ui.paint();
    CHECK(colorIs(f.renderer.pixel(20, 50), 60, 64, 72));

    click(f.ui, 44, 14);
    click(f.ui, 84, 102);
    CHECK(f.saves == 0);
    CHECK(f.panel(4, 28, 160, 92));

    f.can_save = true;
    CHECK(f.ui.needsRedraw());
    f.ui.paint();
    CHECK(!f.ui.needsRedraw());
    click(f.ui, 84, 102);
    CHECK(f.saves == 1);
    click(f.ui, 20, 50);
    CHECK(f.plain == 1);
}

static void testNestedEnabled() {
    Window window("menu", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setStyle(kClassic);
    bool outer = false;
    bool inner = true;
    int n = 0;
    ui.add(enabled(outer, column(enabled(inner, button("A", [&] { ++n; })))));
    ui.paint();
    CHECK(!ui.needsRedraw());
    click(ui, 20, 20);
    CHECK(n == 0);
    outer = true;
    CHECK(ui.needsRedraw());
    click(ui, 20, 20);
    CHECK(n == 1);
}

static void testSubmenuEdges() {
    Window window("menu", 300, 120);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setStyle(kClassic);
    ui.setMenuBar(menuBar(menu("A"), menu("B"), menu("C", item("1", nullptr), menu("Sub", item("x", nullptr), item("y", nullptr)))));
    ui.paint();
    click(ui, 204, 14);
    ui.paint();
    CHECK(has(ui.drawList().rects(), 140, 28, 160, 64));
    move(ui, 200, 74);
    ui.paint();
    CHECK(has(ui.drawList().rects(), 140, 56, 160, 64));

    Window tall("menu", 300, 300);
    Renderer tall_renderer(tall);
    Ui tall_ui(tall, tall_renderer);
    tall_ui.setStyle(kClassic);
    int x = 0;
    tall_ui.setMenuBar(menuBar(menu("A"), menu("B"), menu("C", item("1", nullptr), menu("Sub", item("x", [&] { ++x; }), item("y", nullptr)))));
    tall_ui.paint();
    click(tall_ui, 204, 14);
    move(tall_ui, 200, 74);
    tall_ui.paint();
    CHECK(has(tall_ui.drawList().rects(), 140, 88, 160, 64));
    CHECK(has(tall_ui.drawList().rects(), 140, 60, 160, 28));
    move(tall_ui, 200, 80);
    click(tall_ui, 200, 106);
    CHECK(x == 1);
}

static void testAim() {
    SubFixture f;
    f.can_save = true;
    click(f.ui, 44, 14);
    move(f.ui, 84, 74);
    move(f.ui, 110, 90);
    CHECK(f.ui.aiming());
    CHECK(f.panel(164, 56, 160, 92));
    move(f.ui, 140, 100);
    CHECK(f.ui.aiming());
    move(f.ui, 200, 102);
    CHECK(!f.ui.aiming());
    CHECK(f.panel(164, 56, 160, 92));

    move(f.ui, 84, 74);
    move(f.ui, 84, 46);
    CHECK(!f.ui.aiming());
    CHECK(!f.panel(164, 56, 160, 92));

    move(f.ui, 84, 74);
    move(f.ui, 110, 92);
    CHECK(f.ui.aiming());
    f.ui.stopAiming();
    CHECK(!f.ui.aiming());
    CHECK(!f.panel(164, 56, 160, 92));

    move(f.ui, 84, 74);
    move(f.ui, 110, 92);
    click(f.ui, 110, 92);
    CHECK(f.saves == 1);
}

static void press(Ui& ui, Key k, bool ctrl = false, bool shift = false, bool alt = false, bool repeat = false) {
    Event e;
    e.type = EventType::KeyDown;
    e.key = k;
    e.ctrl = ctrl;
    e.shift = shift;
    e.alt = alt;
    e.repeat = repeat;
    ui.handle(e);
}

static void testShortcuts() {
    Window window("menu", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setStyle(kClassic);
    int n = 0, s = 0, f5 = 0, del = 0, odd = 0, minus = 0;
    bool wrap = false, can_save = false, group = true;
    ui.setMenuBar(menuBar(
        menu("File", item("New", "Ctrl+N", [&] { ++n; }), enabled(can_save, item("Save", "ctrl + shift + s", [&] { ++s; })),
             menu("More", item("Reload", "F5", [&] { ++f5; }), item("Delete", "Del", [&] { ++del; }))),
        enabled(group, menu("View", check("Wrap", "Alt+W", wrap), item("Smaller", "Ctrl+-", [&] { ++minus; }), item("Odd", "Hyper+Q", [&] { ++odd; }), item("Bad", "Ctrl+", [&] { ++odd; })))));
    ui.paint();
    press(ui, Key::N, true);
    CHECK(n == 1);
    press(ui, Key::N);
    press(ui, Key::N, true, true);
    press(ui, Key::N, true, false, false, true);
    CHECK(n == 1);
    press(ui, Key::S, true, true);
    CHECK(s == 0);
    can_save = true;
    press(ui, Key::S, true, true);
    CHECK(s == 1);
    press(ui, Key::F5);
    press(ui, Key::Delete);
    press(ui, Key::Minus, true);
    CHECK(f5 == 1 && del == 1 && minus == 1);
    press(ui, Key::W, false, false, true);
    CHECK(wrap);
    group = false;
    press(ui, Key::W, false, false, true);
    CHECK(wrap);
    group = true;
    press(ui, Key::Q);
    press(ui, Key::Q, true);
    press(ui, Key::None, true);
    CHECK(odd == 0);

    click(ui, 44, 14);
    press(ui, Key::N, true);
    CHECK(n == 2);
    ui.paint();
    CHECK(!has(ui.drawList().rects(), 4, 28, 160, 92));
}

static void testFixedEnabled() {
    Window window("menu", 300, 200);
    Renderer renderer(window);
    Ui ui(window, renderer);
    ui.setStyle(kClassic);
    int n = 0, s = 0, v = 0, a = 0, b = 0, c = 0;
    bool flag = false;
    ui.setMenuBar(menuBar(
        menu("File", item("New", "Ctrl+N", [&] { ++n; }).enabled(true), item("Save", "Ctrl+S", [&] { ++s; }).enabled(false)),
        menu("View", item("Zoom", "Ctrl+Z", [&] { ++v; })).enabled(false)
    ));
    ui.add(column(
        button("A", [&] { ++a; }).enabled(false),
        enabled(false, button("B", [&] { ++b; })),
        button("C", [&] { ++c; }).enabled(true).enabled(flag)
    ));
    ui.paint();
    press(ui, Key::N, true);
    press(ui, Key::S, true);
    press(ui, Key::Z, true);
    CHECK(n == 1 && s == 0 && v == 0);
    for (int i = 0; i < 3; ++i) press(ui, Key::Tab);
    press(ui, Key::Space);
    click(ui, 20, 48);
    click(ui, 20, 84);
    CHECK(a == 0 && b == 0 && c == 0);
    flag = true;
    ui.paint();
    click(ui, 20, 120);
    CHECK(c == 1);
}

static SDL_Event motion(float x, float y) {
    SDL_Event s{};
    s.type = SDL_EVENT_MOUSE_MOTION;
    s.motion.x = x;
    s.motion.y = y;
    return s;
}

static Uint32 SDLCALL quitLater(void*, SDL_TimerID, Uint32) {
    SDL_Event s{};
    s.type = SDL_EVENT_QUIT;
    SDL_PushEvent(&s);
    return 0;
}

static void testAimTimeout() {
    SubFixture f;
    click(f.ui, 44, 14);
    move(f.ui, 84, 74);
    f.can_save = true;
    SDL_Event s = motion(110, 92);
    CHECK(SDL_PushEvent(&s));
    SDL_AddTimer(900, quitLater, nullptr);
    Font none;
    f.ui.setFont(none);
    f.ui.run();
    CHECK(!f.ui.aiming());
    CHECK(!has(f.ui.drawList().rects(), 164, 56, 160, 92));
    CHECK(has(f.ui.drawList().rects(), 4, 28, 160, 92));
}

static void push(SDL_Event s) { CHECK(SDL_PushEvent(&s)); }

static SDL_Event button(SDL_EventType type, float x, float y) {
    SDL_Event s{};
    s.type = type;
    s.button.button = SDL_BUTTON_LEFT;
    s.button.x = x;
    s.button.y = y;
    return s;
}

static void testRun() {
    Fixture f;
    push(button(SDL_EVENT_MOUSE_BUTTON_DOWN, 44, 14));
    push(button(SDL_EVENT_MOUSE_BUTTON_UP, 44, 14));
    push(button(SDL_EVENT_MOUSE_BUTTON_DOWN, 84, 46));
    push(button(SDL_EVENT_MOUSE_BUTTON_UP, 84, 46));
    SDL_Event quit{};
    quit.type = SDL_EVENT_QUIT;
    push(quit);
    Font none;
    f.ui.setFont(none);
    f.ui.run();
    CHECK(f.news == 1);
    CHECK(f.ui.closed());
}

int main() {
    testLayout();
    testOpenClose();
    testHoverSwitch();
    testItemClick();
    testOutsideClick();
    testEscape();
    testBlocking();
    testRightEdge();
    testOrder();
    testFont();
    testReplace();
    testEmpty();
    testSubmenu();
    testItems();
    testCheck();
    testEnabled();
    testNestedEnabled();
    testSubmenuEdges();
    testAim();
    testAimTimeout();
    testShortcuts();
    testFixedEnabled();
    testRun();
    std::printf(failed ? "%d FAILED\n" : "all checks passed\n", failed);
    return failed != 0;
}
